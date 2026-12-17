// All badge_* calls run on the main task. Only decoded inputs cross tasks.
#include "badge.h"
#include "gauge.h"
#include "ota.h"
#include "output.h"
#include "radio.h"
#include "sound.h"
#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "bsp_pins.h"
#include "bsp_qmi8658a.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_pm.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <inttypes.h>
#include <stdatomic.h>

#define TAG "cael"
#define ROWS 20
#define KEY_QUEUE_SIZE 16
typedef struct { int64_t at_us; uint8_t key, down; } Button;
typedef struct { uint32_t count, keys, max_us; uint64_t total_us; int64_t finished_us; } Stats;
static QueueHandle_t keys;
static SemaphoreHandle_t transferred;
static uint16_t *line[2];
static nvs_handle_t storage;

static uint32_t millis(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void button(bsp_btn_t id, bsp_btn_ev_t event, void *unused) {
    if (event != BSP_BTN_PRESS && event != BSP_BTN_RELEASE) return;
    Button input = {esp_timer_get_time(), (uint8_t)id, event == BSP_BTN_PRESS};
    xQueueSend(keys, &input, 0);
}

static bool IRAM_ATTR finished(esp_lcd_panel_io_handle_t panel,
                               esp_lcd_panel_io_event_data_t *event, void *ctx) {
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(transferred, &wake);
    return wake == pdTRUE;
}

static void lcd_start(void) {
    ESP_ERROR_CHECK(bsp_display_init());
    transferred = xSemaphoreCreateBinary();
    if (!transferred) ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    esp_lcd_panel_io_callbacks_t hooks = { .on_color_trans_done = finished };
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(bsp_display_io(), &hooks, NULL));
    for (unsigned i = 0; i < 2; i++) {
        line[i] = heap_caps_aligned_alloc(4, BSP_LCD_W * ROWS * sizeof(uint16_t), MALLOC_CAP_DMA);
        if (!line[i]) ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }
}

static void wait_for_spi(void) {
    // Do not reuse the DMA region if a transfer has stalled.
    if (!xSemaphoreTake(transferred, pdMS_TO_TICKS(250))) ESP_ERROR_CHECK(ESP_ERR_TIMEOUT);
}

static void render(int y, int end, Stats *stats) {
    if (y < 0 || end > BSP_LCD_H || y >= end) return;
    int64_t start = esp_timer_get_time();
    unsigned strip = 0;
    for (; y < end; y += ROWS, ++strip) {
        const int n = (end - y) < ROWS ? (end - y) : ROWS;
        uint16_t *p = line[strip & 1];
        badge_render(p, y, n); // CAEL_LCD_WIRE_ORDER produces DMA-ready bytes.
        if (strip) wait_for_spi(); // rendering overlapped the previous transfer
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(bsp_display_panel(), 0,y,BSP_LCD_W,y+n,p));
    }
    wait_for_spi();
    stats->finished_us = esp_timer_get_time();
    uint32_t us = (uint32_t)(stats->finished_us - start);
    stats->total_us += us;
    stats->count++;
    if (us > stats->max_us) stats->max_us = us;
}

// Disconnect and reboot after a confirmed unpair. Clear only NimBLE's namespace
// at next boot, before its store, controller and RAM resolving list are active.
static bool start_storage(uint32_t *prefs) {
    if (nvs_flash_init() != ESP_OK || nvs_open("cael", NVS_READWRITE, &storage) != ESP_OK)
        return false;
    esp_err_t pref_result = nvs_get_u32(storage, "prefs", prefs);
    if (pref_result != ESP_OK && pref_result != ESP_ERR_NVS_NOT_FOUND) return false;
    uint8_t forget = 0;
    esp_err_t rc = nvs_get_u8(storage, "unpair", &forget);
    if (rc != ESP_OK && rc != ESP_ERR_NVS_NOT_FOUND) return false;
    if (!forget) return true;
    nvs_handle_t bonds;
    if (nvs_open("nimble_bond", NVS_READWRITE, &bonds) != ESP_OK) return false;
    rc = nvs_erase_all(bonds);
    if (rc == ESP_OK) rc = nvs_commit(bonds);
    nvs_close(bonds);
    if (rc != ESP_OK || nvs_erase_key(storage, "unpair") != ESP_OK ||
        nvs_commit(storage) != ESP_OK) return false;
    ESP_LOGI(TAG, "Owner bond cleared");
    return true;
}

static uint32_t last_prefs;

static void save_settings(bool writable, uint32_t now) {
    static uint32_t edited;
    static bool dirty;
    if (badge_ota()) {
        if (writable && nvs_set_u8(storage, "ota", 1) == ESP_OK && nvs_commit(storage) == ESP_OK) {
            ESP_LOGI(TAG, "Rebooting into Wi-Fi OTA mode");
            esp_restart();
        } else {
            ESP_LOGE(TAG, "Could not store OTA request");
        }
    }
    if (!writable) return;
    uint32_t current = badge_prefs();
    if (last_prefs != current) {
        dirty = true;
        last_prefs = current;
        edited = now;
    }
    bool reset = badge_unpair();
    if (reset) {
        if (nvs_set_u8(storage, "unpair", 1) != ESP_OK ||
            nvs_set_u32(storage, "prefs", current) != ESP_OK || nvs_commit(storage) != ESP_OK)
            ESP_LOGE(TAG, "Could not store unpair request");
        else esp_restart();
    } else if (dirty && now - edited >= 650) {
        if (nvs_set_u32(storage, "prefs", current) == ESP_OK && nvs_commit(storage) == ESP_OK)
            dirty = false;
        else ESP_LOGW(TAG, "Could not store preferences");
        edited = now;
    }
}

static int tilt(int prior, float g) {
    if (g < -1.f) g = -1.f;
    if (g > 1.f) g = 1.f;
    return (prior * 2 + (int)(g * 100)) / 3;
}

static atomic_int soc = -1;
static atomic_bool motion, screen_asleep;
static atomic_int tx, ty;

// The fuel gauge can take seconds to settle after a cold start. Neither this
// nor a missing IMU should delay the first animation, pairing or key handling.
static void sample_sensors(void *unused) {
    bool imu = false;
    for (int i = 0; i < 3 && !imu; ++i) imu = bsp_qmi8658a_present();
    motion = imu && bsp_qmi8658a_init() == ESP_OK;
    esp_err_t result = bsp_battery_init();
    bool gauge = result == ESP_OK || result == ESP_ERR_TIMEOUT;
    ESP_LOGI(TAG, "Sensors: gauge=%d motion=%d", gauge, (int)motion);
    if (!motion && !gauge) {
        vTaskDelete(NULL);
        return;
    }
    uint32_t started = millis(), battery_at = started - 1000;
    bool settled = !gauge;
    for (;;) {
        uint32_t now = millis();
        if (gauge && now - battery_at >= (settled ? 30000u : 1000u)) {
            int mv = bsp_battery_mv();
            soc = gauge_percent(&settled, now - started, mv, mv > 0 ? bsp_battery_soc() : -1);
            battery_at = now;
        }
        bool asleep = screen_asleep;
        if (motion && !asleep) {
            bsp_qmi8658a_sample_t sample;
            if (bsp_qmi8658a_read(&sample) == ESP_OK) {
                tx = tilt(tx, sample.accel_g[0]);
                ty = tilt(ty, sample.accel_g[1]);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(motion ? (asleep ? 500 : 65) : (settled ? 30000 : 1000)));
    }
}

static bool present(uint32_t now, bool event_frame, OutputState *out, Stats *stats, int *level) {
    int y0 = 0, y1 = 0;
    bool draw = badge_tick(now, &y0, &y1);
    OutputPlan plan = output_step(out, now, badge_sleeping(), badge_power_phase(),
                                  badge_brightness(), draw);
    screen_asleep = out->sleeping;
    // Always consume the UI's pending sound, even if playback is suppressed.
    *level = sound_service(badge_sound(), badge_mic(), plan.mute);
    if (plan.transfer) {
        if (plan.full) render(0, BSP_LCD_H, stats);
        else render(y0, y1, stats);
        if (event_frame) ESP_LOGI(TAG, "Event frame transferred");
    }
    // render() waits for the final DMA completion. Never light stale RAM on wake.
    if (plan.light_changed) bsp_display_backlight(out->brightness);
    if (plan.phase_changed) ESP_LOGI(TAG, "power phase=%d", out->phase);
    return plan.transfer;
}

static void report(uint32_t now, Stats *s, int soc, bool motion, OutputState *out) {
    ESP_LOGI(TAG, "health t=%"PRIu32" frames=%"PRIu32" mean_us=%"PRIu32" max_us=%"PRIu32
             " heap=%u min=%u largest=%u stack=%u ble=%d packets=%"PRIu32" battery=%d"
             " motion=%d keys=%"PRIu32" phase=%d sleeping=%d brightness=%d sleep_ms=%"PRIu32,
             now, s->count,
             s->count ? (uint32_t)(s->total_us / s->count) : 0, s->max_us,
             (unsigned)esp_get_free_heap_size(), (unsigned)esp_get_minimum_free_heap_size(),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
             (unsigned)uxTaskGetStackHighWaterMark(NULL), radio_state(), radio_packets(),
             soc, motion, s->keys, out->phase, out->sleeping, out->brightness, out->sleep_ms);
    *s = (Stats){0};
    out->sleep_ms = 0;
}

void app_main(void) {
    // The display gets the first slice even during audio startup. SPI/DMA
    // waits and timed polling leave the codec task room to fill its buffers.
    vTaskPrioritySet(NULL, 5);
    uint32_t prefs = 0;
    bool writable = start_storage(&prefs);
    if (!writable) ESP_LOGW(TAG, "NVS unavailable. Offline mode, existing data unchanged");
    ESP_LOGI(TAG, "Boot reason %d", esp_reset_reason());
    if (writable) {
        uint8_t ota_requested = 0;
        esp_err_t ota_rc = nvs_get_u8(storage, "ota", &ota_requested);
        if (ota_rc == ESP_OK && ota_requested) {
            if (nvs_erase_key(storage, "ota") != ESP_OK || nvs_commit(storage) != ESP_OK)
                ESP_LOGW(TAG, "Could not clear OTA request");
            nvs_close(storage);
            ESP_LOGI(TAG, "Starting Wi-Fi OTA mode");
            ota_run_ap_mode();
        } else if (ota_rc != ESP_OK && ota_rc != ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGW(TAG, "Could not read OTA request: %s", esp_err_to_name(ota_rc));
        }
    }
    esp_pm_config_t pm = {
        .max_freq_mhz = 160,
        .min_freq_mhz = 40,
        .light_sleep_enable = true,
    };
    esp_err_t pm_rc = esp_pm_configure(&pm);
    if (pm_rc == ESP_OK) {
        ESP_LOGI(TAG, "Power management: 40-160 MHz, light sleep");
    } else {
        pm.light_sleep_enable = false;
        pm_rc = esp_pm_configure(&pm);
        if (pm_rc == ESP_OK)
            ESP_LOGI(TAG, "Power management: 40-160 MHz");
        else
            ESP_LOGW(TAG, "Power management unavailable: %s", esp_err_to_name(pm_rc));
    }
    lcd_start();
    keys = xQueueCreate(KEY_QUEUE_SIZE, sizeof(Button));
    bool controls = keys && bsp_button_init(button, NULL) == ESP_OK;
    if (!controls) ESP_LOGE(TAG, "Buttons unavailable");
    esp_err_t ota_valid = esp_ota_mark_app_valid_cancel_rollback();
    if (ota_valid != ESP_OK)
        ESP_LOGW(TAG, "OTA mark valid: %s", esp_err_to_name(ota_valid));
    badge_init(millis(), prefs);
    last_prefs = badge_prefs();
    Stats stats = {0};
    OutputState outputs = { .brightness = -1, .phase = -1 };
    int level = 0;
    present(millis(), false, &outputs, &stats, &level);

    if (bsp_i2c_init() == ESP_OK) {
        if (xTaskCreate(sample_sensors, "sensors", 4096, NULL, 2, NULL) != pdPASS)
            ESP_LOGW(TAG, "Sensors unavailable");
        sound_start();
    }
    if (writable && !radio_start(badge_bluetooth())) ESP_LOGE(TAG, "BLE unavailable");
    ESP_LOGI(TAG, "Running: keys=%d panel=%dx%d", controls, BSP_LCD_W, BSP_LCD_H);
    uint32_t log_at = millis();
    bool first = true;
    while (true) {
        Button event;
        int64_t pressed[KEY_QUEUE_SIZE];
        unsigned n = 0;
        while (controls && n < KEY_QUEUE_SIZE && xQueueReceive(keys, &event, 0)) {
            uint32_t before = badge_prefs();
            badge_key((uint32_t)(event.at_us / 1000), event.key, event.down);
            if (before != badge_prefs())
                ESP_LOGI(TAG, "Local edit device_us=%" PRId64, esp_timer_get_time());
            if (event.down) pressed[n++] = event.at_us;
        }
        stats.keys += n;
        uint32_t now = millis();
        bool event_frame = radio_poll(now, badge_bluetooth());
        badge_sensors(soc, tx, ty, level);
        bool draw = present(now, event_frame, &outputs, &stats, &level);
        // Match each debounced press only to the first frame containing it.
        // Log elapsed time alone, never the key, passcode or display contents.
        for (unsigned i = 0; draw && i < n; ++i)
            if (stats.finished_us >= pressed[i])
                ESP_LOGI(TAG, "Key frame us=%" PRId64, stats.finished_us - pressed[i]);
        radio_publish(millis());
        save_settings(writable, now);
        if (now - log_at >= (first ? 1500 : 10000)) {
            report(now, &stats, soc, motion, &outputs);
            log_at = now;
            first = false;
        }
        if (outputs.sleeping && controls) {
            // Wake immediately on a key. The next loop consumes it exactly once.
            (void)xQueuePeek(keys, &event, pdMS_TO_TICKS(500));
        } else {
            vTaskDelay(pdMS_TO_TICKS(outputs.sleeping ? 500 : draw ? 2 : 9));
        }
    }
}
