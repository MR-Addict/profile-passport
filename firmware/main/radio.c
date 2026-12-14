#include "radio.h"
#include "line.h"
#include "report.h"
#include "badge.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "host/ble_hs_mbuf.h"
#include "host/ble_sm.h"
#include "host/ble_store.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "os/os_mbuf.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <inttypes.h>
#include <stdatomic.h>
#include <string.h>

// NimBLE's base store implementation is linked by CONFIG_BT_NIMBLE_NVS_PERSIST.
void ble_store_config_init(void);

#define TAG "cael.ble"
#define NAME "Cael Passport"
// UUID bytes in little-endian ATT order. Last four bytes denote the service or RX.
#define UUID(id) BLE_UUID128_INIT(0x01,0x00,0x10,0xf0,0xde,0xc0,0x2e,0x91, \
                                  0xfd,0x47,0xac,0xbe,id,0xca,0xb2,0x7f)
static const ble_uuid128_t service_id = UUID(0x10);
static const ble_uuid128_t write_id = UUID(0x11);
static const ble_uuid128_t report_id = UUID(0x12);

// The host task owns GAP and the stream. The UI task accesses only queue / atomics.
static uint16_t connection = BLE_HS_CONN_HANDLE_NONE;
static uint8_t own_addr;
static int64_t opened;
static LineReader reader;
static struct ble_npl_callout heartbeat;
static QueueHandle_t inbox, latest;
static struct ble_npl_event publish_event;
static uint16_t report_handle, changed_handle;
static ReportHistory history;
static bool subscribed, knows_report, changed_enabled, changed_sent;
static int64_t verified_at;
static atomic_uint session;
static atomic_bool refresh;
static atomic_bool requested;
static atomic_bool authenticated;
static atomic_int passkey = -1;
static bool ready;
// Only the UI task mutates these values and calls badge_*.
static uint32_t received, ticket, ui_session;

static bool secure(uint16_t handle) {
    struct ble_gap_conn_desc d;
    return requested && handle != BLE_HS_CONN_HANDLE_NONE && handle == connection &&
           ble_gap_conn_find(handle, &d) == 0 &&
           d.sec_state.encrypted && d.sec_state.authenticated &&
           d.sec_state.bonded && d.sec_state.key_size == 16;
}

static void secured(void) {
    if (!authenticated) {
        verified_at = esp_timer_get_time();
        authenticated = true;
        refresh = true;
        ESP_LOGI(TAG, "Encrypted owner link ready");
    }
    passkey = -1;
}

// A read always returns the newest frame, even between throttled notifications.
static int read_report(uint16_t handle, uint16_t attribute,
                       struct ble_gatt_access_ctxt *ctx, void *arg) {
    if (ctx->op != BLE_GATT_ACCESS_OP_READ_CHR) return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    if (!secure(handle)) return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
    secured();
    BadgeReport value;
    if (xQueuePeek(latest, &value, 0) != pdTRUE) return BLE_ATT_ERR_UNLIKELY;
    report_for_read(&value, session);
    if (os_mbuf_append(ctx->om, value.bytes, sizeof value.bytes))
        return BLE_ATT_ERR_INSUFFICIENT_RES;
    knows_report = true;
    ESP_LOGI(TAG, "Report read");
    return 0;
}

// Only the host task touches handles, subscription state or mbufs. Check the
// current link again here, not just when the event was posted from the UI.
static void notify_latest(struct ble_npl_event *event) {
    if (!subscribed || !authenticated || !secure(connection)) return;
    BadgeReport value;
    if (xQueuePeek(latest, &value, 0) != pdTRUE || value.session != session) return;
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    if (!report_due(&history, &value, now)) return;
    struct os_mbuf *om = ble_hs_mbuf_from_flat(value.bytes, sizeof value.bytes);
    if (!om) return;
    // NimBLE consumes the mbuf on both success and failure. Reconcile retries
    // failed submissions without marking the snapshot as delivered.
    if (ble_gatts_notify_custom(connection, report_handle, om) == 0) {
        history = (ReportHistory){ .sent = value, .at = now, .valid = true };
        ESP_LOGI(TAG, "Report submitted device_us=%" PRId64, esp_timer_get_time());
    }
}

static int receive_write(uint16_t handle, uint16_t attribute,
                         struct ble_gatt_access_ctxt *ctx, void *arg) {
    if (ctx->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
    // The first authorized write can race the ENC_CHANGE notification.
    if (!secure(handle)) return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
    secured();
    int result = 0;
    for (struct os_mbuf *mb = ctx->om; mb; mb = SLIST_NEXT(mb, om_next)) {
        for (int i = 0; i < mb->om_len; ++i) {
            if (line_push(&reader, mb->om_data[i]) &&
                xQueueSend(inbox, reader.value, 0) != pdTRUE)
                result = BLE_ATT_ERR_INSUFFICIENT_RES;
        }
    }
    return result;
}

static const struct ble_gatt_svc_def services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &service_id.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            { .uuid = &write_id.u, .access_cb = receive_write,
              .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC |
                       BLE_GATT_CHR_F_WRITE_AUTHEN, .min_key_size = 16 },
            { .uuid = &report_id.u, .access_cb = read_report, .val_handle = &report_handle,
              .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_READ_AUTHEN |
                       BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC |
                       BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN, .min_key_size = 16 },
            {0}
        }
    },
    {0}
};

static void clear_link(void) {
    authenticated = false;
    subscribed = knows_report = changed_enabled = changed_sent = false;
    history = (ReportHistory){0};
    verified_at = 0;
    passkey = -1;
    connection = BLE_HS_CONN_HANDLE_NONE;
    reader = (LineReader){0};
    xQueueReset(inbox);
    atomic_fetch_add(&session, 1u);
}

static int gap_event(struct ble_gap_event *e, void *unused) {
    switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (e->connect.status == 0) {
            connection = e->connect.conn_handle;
            opened = esp_timer_get_time();
            // Trigger OS pairing on the Mac's first encrypted characteristic write.
            ESP_LOGI(TAG, "Central connected");
        }
        break;
    case BLE_GAP_EVENT_PASSKEY_ACTION: {
        int count = 0;
        int rc = ble_store_util_count(BLE_STORE_OBJ_TYPE_OUR_SEC, &count);
        // Never evict the owner on an unsolicited pairing attempt.
        if (rc || count || !requested || connection != e->passkey.conn_handle ||
            e->passkey.params.action != BLE_SM_IOACT_DISP) {
            ble_gap_terminate(e->passkey.conn_handle, BLE_ERR_REM_USER_CONN_TERM);
            return 0;
        }
        uint32_t entropy;
        do { entropy = esp_random(); } while (entropy >= 4294000000u);
        struct ble_sm_io input = { .action = BLE_SM_IOACT_DISP,
                                   .passkey = entropy % 1000000u };
        passkey = input.passkey;
        ESP_LOGI(TAG, "Pairing code on display");
        rc = ble_sm_inject_io(connection, &input);
        if (rc) {
            passkey = -1;
            ble_gap_terminate(connection, BLE_ERR_REM_USER_CONN_TERM);
        }
        return rc;
    }
    case BLE_GAP_EVENT_REPEAT_PAIRING:
        return BLE_GAP_REPEAT_PAIRING_IGNORE; // First unpair at the badge.
    case BLE_GAP_EVENT_ENC_CHANGE:
        if (e->enc_change.conn_handle != connection) break;
        passkey = -1;
        if (e->enc_change.status == 0 && secure(connection)) secured();
        else {
            authenticated = false;
            ble_gap_terminate(connection, BLE_ERR_REM_USER_CONN_TERM);
        }
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (e->subscribe.conn_handle != connection) break;
        // RESTORE may precede ENC_CHANGE. A restored CCCD alone never grants access.
        if (e->subscribe.attr_handle == report_handle) {
            subscribed = e->subscribe.cur_notify;
            history.valid = false;
            if (subscribed) {
                knows_report = true;
                refresh = true;
                ESP_LOGI(TAG, "Report subscribed");
            }
        } else if (e->subscribe.attr_handle == changed_handle) {
            changed_enabled = e->subscribe.cur_indicate;
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        clear_link();
        ESP_LOGI(TAG, "Disconnected");
        break;
    default:
        break;
    }
    return 0;
}

static int advertise(void) {
    struct ble_hs_adv_fields fields = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .uuids128 = (ble_uuid128_t *)&service_id,
        .num_uuids128 = 1, .uuids128_is_complete = 1
    };
    struct ble_hs_adv_fields scan = {
        .name = (uint8_t *)NAME, .name_len = sizeof(NAME) - 1, .name_is_complete = 1
    };
    struct ble_gap_adv_params adv = {
        .conn_mode = BLE_GAP_CONN_MODE_UND, .disc_mode = BLE_GAP_DISC_MODE_GEN,
        .itvl_min = 320, .itvl_max = 400
    };
    int rc = ble_gap_adv_set_fields(&fields);
    if (!rc) rc = ble_gap_adv_rsp_set_fields(&scan);
    if (!rc) rc = ble_gap_adv_start(own_addr, NULL, BLE_HS_FOREVER, &adv, gap_event, NULL);
    return rc;
}

static void reconcile(struct ble_npl_event *event) {
    uint32_t delay_ms = 350;
    if (ble_hs_synced()) {
        if (connection != BLE_HS_CONN_HANDLE_NONE) {
            if (!requested || (!authenticated && esp_timer_get_time() - opened > 40000000))
                ble_gap_terminate(connection, BLE_ERR_REM_USER_CONN_TERM);
            else if (authenticated && secure(connection)) {
                // Existing owners can have a cached CA10 with only CA11. Let
                // an up-to-date client read or restore CA12 first. Signal once
                // per affected link, only when the standard 2A05 CCCD permits it.
                if (changed_enabled && !changed_sent && !knows_report &&
                    esp_timer_get_time() - verified_at >= 700000) {
                    changed_sent = true;
                    ble_svc_gatt_changed(1, UINT16_MAX);
                    ESP_LOGI(TAG, "Service changed");
                }
                notify_latest(NULL);
            }
        } else if (!requested) {
            if (ble_gap_adv_active()) ble_gap_adv_stop();
        } else if (!ble_gap_adv_active()) {
            int rc = advertise();
            if (rc) {
                ESP_LOGW(TAG, "Advertising retry (%d)", rc);
                delay_ms = 3000;
            } else ESP_LOGI(TAG, "Advertising " NAME);
        }
    }
    ble_npl_callout_reset(&heartbeat, ble_npl_time_ms_to_ticks32(delay_ms));
}

static void synced(void) {
    int rc = ble_hs_util_ensure_addr(0);
    if (!rc) rc = ble_hs_id_infer_auto(0, &own_addr);
    if (rc) ESP_LOGE(TAG, "Address unavailable (%d)", rc);
    else {
        if (ble_gatts_find_chr(BLE_UUID16_DECLARE(0x1801),
                               BLE_UUID16_DECLARE(BLE_SVC_GATT_CHR_SERVICE_CHANGED_UUID16),
                               NULL, &changed_handle))
            ESP_LOGW(TAG, "Service Changed unavailable");
        reconcile(NULL);
    }
}

static void reset_host(int reason) {
    clear_link();
    ESP_LOGW(TAG, "BLE host restarting (%d)", reason);
}

static void host_task(void *args) {
    nimble_port_run();
    nimble_port_freertos_deinit();
}

bool radio_start(bool enabled) {
    requested = enabled;
    inbox = xQueueCreate(8, sizeof(reader.value));
    latest = xQueueCreate(1, sizeof(BadgeReport));
    if (!inbox || !latest || nimble_port_init() != ESP_OK) return false;
    BadgeReport seed = {0};
    badge_report(seed.bytes); // First frame is already on the panel.
    xQueueOverwrite(latest, &seed);
    ble_npl_event_init(&publish_event, notify_latest, NULL);
    ble_hs_cfg.sync_cb = synced;
    ble_hs_cfg.reset_cb = reset_host;
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_ONLY;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 1;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_sc_only = 1;
    ble_hs_cfg.sm_sec_lvl = 4;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = ble_hs_cfg.sm_our_key_dist;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    if (ble_svc_gap_device_name_set(NAME) || ble_gatts_count_cfg(services) ||
        ble_gatts_add_svcs(services)) return false;
    ble_store_config_init();
    if (ble_npl_callout_init(&heartbeat, nimble_port_get_dflt_eventq(), reconcile, NULL)
        != BLE_NPL_OK) return false;
    nimble_port_freertos_init(host_task);
    ready = true;
    return true;
}

bool radio_poll(uint32_t now, bool enabled) {
    static int last_code = -1;
    static int last_power = -1;
    static bool linked;
    if (!ready) return false;
    bool event = false;
    requested = enabled;
    uint32_t current = session;
    if (ui_session != current) {
        // A disconnect/reconnect can occur between two UI polls.
        if (linked) badge_link(now, 0);
        linked = false;
        last_code = last_power = -1;
        badge_passkey(-1);
        ui_session = current;
    }
    bool live = enabled && authenticated;
    int code = enabled ? passkey : -1;
    if (code != last_code) badge_passkey(last_code = code);
    if (live != linked) badge_link(now, linked = live);
    if (!live) last_power = -1;
    if (live) {
        char line[sizeof(reader.value)];
        for (int n = 0; n < 8 && xQueueReceive(inbox, line, 0) == pdTRUE; ++n) {
            bool accepted = badge_receive(now, line);
            if (accepted) ++received;
            if (!strncmp(line, "C2,", 3)) {
                // Conflict and invalid commands also produce a response. Each
                // command gets a UI/output pass before another can be consumed.
                ++ticket;
                if (accepted) ESP_LOGI(TAG, "Command applied device_us=%" PRId64, esp_timer_get_time());
                break;
            }
            if (accepted) {
                if (line[0] == 'E') event = true;
                // The validated state is 0..2, possibly with leading zeros.
                // Ignore changes to all other fields and never log the payload.
                if (!strncmp(line, "P2,", 3)) {
                    const char *end = strchr(line + 3, ',');
                    if (end && end[-1] != last_power) {
                        last_power = end[-1];
                        ESP_LOGI(TAG, "Power hint changed");
                    }
                }
            }
            else ESP_LOGW(TAG, "Invalid state packet ignored");
        }
    }
    return event;
}

void radio_publish(uint32_t now) {
    static BadgeReport previous;
    static uint32_t posted;
    if (!ready) return;
    BadgeReport value = { .session = ui_session, .ticket = ticket };
    badge_report(value.bytes);
    bool changed = report_differs(&previous, &value);
    if (changed) {
        previous = value;
        xQueueOverwrite(latest, &value);
    }
    if (authenticated && (atomic_exchange(&refresh, false) || changed || now - posted >= 10000)) {
        posted = now;
        ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &publish_event);
    }
}

int radio_state(void) {
    return !ready ? -1 : !requested ? 0 : authenticated ? 2 : 1;
}
uint32_t radio_packets(void) { return received; }
