// Minimal Wi-Fi AP firmware upload server. No BLE, audio, sensors or display
// tasks are started in this mode; the badge either uploads a new image into the
// inactive OTA partition and reboots, or times out / exits on a button press.
#include "ota.h"
#include "bsp_button.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cael.ota"
#define AP_SSID "Cael-OTA"
#define OTA_IDLE_MS (5u * 60u * 1000u)
#define OTA_CHUNK 4096

static atomic_bool exit_requested;
static volatile uint32_t last_activity;
static httpd_handle_t server;

static uint32_t now_ms(void) {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void touch(void) {
    last_activity = now_ms();
}

static void boot_out(const char *stage, esp_err_t err) {
    ESP_LOGE(TAG, "%s failed: %s", stage, esp_err_to_name(err));
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_restart();
    for (;;) vTaskDelay(portMAX_DELAY);
}

static const char upload_page[] =
    "<!doctype html><html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Cael OTA</title></head>"
    "<body style='font-family:sans-serif;max-width:480px;margin:32px auto'>"
    "<h2>Cael Wi-Fi OTA</h2>"
    "<p>Select the application firmware (.bin), then upload.</p>"
    "<input id='f' type='file' accept='.bin'> "
    "<button id='b' onclick='up()'>Upload</button>"
    "<progress id='p' max='100' value='0' style='width:100%;display:none'></progress>"
    "<pre id='s'></pre>"
    "<script>"
    "async function up(){"
    "const f=document.getElementById('f').files[0];"
    "if(!f){s.textContent='Choose a file first';return;}"
    "b.disabled=true;p.style.display='block';s.textContent='Uploading...';"
    "try{const r=await fetch('/ota',{method:'POST',"
    "headers:{'Content-Type':'application/octet-stream'},body:f});"
    "s.textContent=await r.text();}"
    "catch(e){s.textContent='Upload failed: '+e;}"
    "b.disabled=false;}"
    "</script></body></html>";

static esp_err_t root_get(httpd_req_t *req) {
    touch();
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, upload_page);
}

static esp_err_t ota_post(httpd_req_t *req) {
    touch();
    const esp_partition_t *partition = esp_ota_get_next_update_partition(NULL);
    if (!partition) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "No OTA partition");
        return ESP_OK;
    }
    if (req->content_len == 0 || req->content_len > partition->size) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid firmware size");
        return ESP_OK;
    }
    char *buffer = malloc(OTA_CHUNK);
    if (!buffer) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
        return ESP_OK;
    }
    esp_ota_handle_t handle = 0;
    esp_err_t err = esp_ota_begin(partition, req->content_len, &handle);
    if (err != ESP_OK) {
        free(buffer);
        ESP_LOGE(TAG, "esp_ota_begin: %s", esp_err_to_name(err));
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "OTA begin failed");
        return ESP_OK;
    }
    ESP_LOGI(TAG, "Receiving %u bytes into %s", (unsigned)req->content_len, partition->label);
    size_t remaining = req->content_len;
    bool ok = true;
    while (remaining > 0) {
        size_t want = remaining < OTA_CHUNK ? remaining : OTA_CHUNK;
        int received = httpd_req_recv(req, buffer, want);
        if (received == HTTPD_SOCK_ERR_TIMEOUT) continue;
        if (received <= 0) {
            ok = false;
            break;
        }
        touch();
        if (esp_ota_write(handle, buffer, (size_t)received) != ESP_OK) {
            ok = false;
            break;
        }
        remaining -= (size_t)received;
    }
    free(buffer);
    if (!ok) {
        esp_ota_abort(handle);
        ESP_LOGW(TAG, "OTA upload aborted");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Upload failed");
        return ESP_OK;
    }
    if (esp_ota_end(handle) != ESP_OK) {
        ESP_LOGW(TAG, "OTA image validation failed");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Image validation failed");
        return ESP_OK;
    }
    if (esp_ota_set_boot_partition(partition) != ESP_OK) {
        ESP_LOGW(TAG, "Could not select boot partition");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not select boot partition");
        return ESP_OK;
    }
    touch();
    ESP_LOGI(TAG, "OTA image accepted; rebooting");
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    (void)httpd_resp_sendstr(req, "OTA complete. Rebooting...\n");
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
    return ESP_OK;
}

static void ota_button(bsp_btn_t id, bsp_btn_ev_t event, void *unused) {
    (void)id;
    (void)unused;
    if (event == BSP_BTN_PRESS || event == BSP_BTN_CLICK || event == BSP_BTN_LONG)
        atomic_store(&exit_requested, true);
}

void ota_run_ap_mode(void) {
    atomic_store(&exit_requested, false);
    esp_err_t err = esp_netif_init();
    if (err != ESP_OK) boot_out("esp_netif_init", err);
    err = esp_event_loop_create_default();
    if (err != ESP_OK) boot_out("esp_event_loop_create_default", err);
    if (!esp_netif_create_default_wifi_ap()) boot_out("create AP netif", ESP_FAIL);

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    err = esp_wifi_init(&init);
    if (err != ESP_OK) boot_out("esp_wifi_init", err);
    wifi_config_t cfg = {0};
    memcpy(cfg.ap.ssid, AP_SSID, strlen(AP_SSID));
    cfg.ap.ssid_len = (uint8_t)strlen(AP_SSID);
    cfg.ap.channel = 1;
    cfg.ap.authmode = WIFI_AUTH_OPEN;
    cfg.ap.max_connection = 1;
    cfg.ap.pmf_cfg.required = false;
    err = esp_wifi_set_mode(WIFI_MODE_AP);
    if (err != ESP_OK) boot_out("esp_wifi_set_mode", err);
    err = esp_wifi_set_config(WIFI_IF_AP, &cfg);
    if (err != ESP_OK) boot_out("esp_wifi_set_config", err);
    err = esp_wifi_start();
    if (err != ESP_OK) boot_out("esp_wifi_start", err);

    touch();
    if (bsp_button_init(ota_button, NULL) == ESP_OK)
        ESP_LOGI(TAG, "Button press exits OTA mode");
    else
        ESP_LOGW(TAG, "Buttons unavailable in OTA mode");

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.max_uri_handlers = 4;
    err = httpd_start(&server, &config);
    if (err != ESP_OK) boot_out("httpd_start", err);
    static const httpd_uri_t root_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_get,
        .user_ctx = NULL,
    };
    static const httpd_uri_t ota_uri = {
        .uri = "/ota",
        .method = HTTP_POST,
        .handler = ota_post,
        .user_ctx = NULL,
    };
    err = httpd_register_uri_handler(server, &root_uri);
    if (err != ESP_OK) boot_out("register /", err);
    err = httpd_register_uri_handler(server, &ota_uri);
    if (err != ESP_OK) boot_out("register /ota", err);

    ESP_LOGI(TAG, "AP '%s' ready at http://192.168.4.1/", AP_SSID);
    while (!atomic_load(&exit_requested)) {
        if (now_ms() - last_activity >= OTA_IDLE_MS) {
            ESP_LOGI(TAG, "OTA idle timeout");
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    if (atomic_load(&exit_requested)) ESP_LOGI(TAG, "OTA mode exit button pressed");
    if (server) httpd_stop(server);
    vTaskDelay(pdMS_TO_TICKS(200));
    esp_restart();
    for (;;) vTaskDelay(portMAX_DELAY);
}
