#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "mbedtls/base64.h"
#include "usb_device_uvc.h"
#include "../../../common/camera_config.h"

extern const uint8_t img1_jpg_start[];
extern const size_t  img1_jpg_size;

#define FRAME_COUNT 2
static uint8_t *frames[FRAME_COUNT];
static size_t s_current_idx = 0;

static uvc_fb_t s_uvc_fb;

#define MAX_JPEG_SIZE (30 * 1024)
static uint8_t *receiving_buffer = NULL;
static size_t  receiving_len = 0;
static bool received = false;
static uint8_t *displaying_buffer = NULL;
static size_t  displaying_len = 0;

void
set_receiving_buffer()
{
    receiving_buffer = frames[1 - s_current_idx];
    receiving_len = 0;
}

static const char *TAG = "ESPNOW_UVC3";

static esp_err_t camera_start_cb(uvc_format_t format, int width, int height, int rate, void *cb_ctx) {
    s_current_idx = 0;
    set_receiving_buffer();
    return ESP_OK;
}

static uvc_fb_t* camera_fb_get_cb(void *cb_ctx) {
    s_uvc_fb.buf = displaying_buffer;
    s_uvc_fb.len = displaying_len;
    s_uvc_fb.width = CAMERA_WIDTH;
    s_uvc_fb.height = CAMERA_HEIGHT;
    s_uvc_fb.format = UVC_FORMAT_JPEG;

    struct timeval tv;
    gettimeofday(&tv, NULL);
    s_uvc_fb.timestamp = tv;

    //vTaskDelay(pdMS_TO_TICKS(100));

    return &s_uvc_fb;
}

static void camera_fb_return_cb(uvc_fb_t *fb, void *cb_ctx) {
}

static void camera_stop_cb(void *cb_ctx) {
}

static void on_espnow_recv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    if (!recv_info || len < 2) {
        return;
    }
    uint8_t flag      = data[0];
    uint8_t chunk_len = data[1];

    if (flag == 0x01) {
        receiving_len   = 0;
    } else if (flag == 0xFF) {
        displaying_buffer = receiving_buffer;
        displaying_len = receiving_len;

        s_current_idx = 1 - s_current_idx;
        set_receiving_buffer();
        received = true;
        return;
    }
    if (receiving_len + chunk_len < MAX_JPEG_SIZE) {
        memcpy(receiving_buffer + receiving_len, data + 2, chunk_len);
        receiving_len += chunk_len;
    }
}

static void init_wifi_and_espnow(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_wifi_get_mac(WIFI_IF_STA, mac));
    ESP_LOGI(TAG, "Local STA MAC: " MACSTR, MAC2STR(mac));

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_espnow_recv));
}

void
init_frames()
{
    frames[0] = (uint8_t *) malloc(MAX_JPEG_SIZE);
    if (!frames[0]) {
        ESP_LOGW(TAG, "malloc error(1)");
        while(1);
    }
    memcpy(frames[0], img1_jpg_start, img1_jpg_size);
    frames[1] = (uint8_t *) malloc(MAX_JPEG_SIZE);
    if (!frames[1]) {
        ESP_LOGW(TAG, "malloc error(1)");
        while(1);
    }
    memcpy(frames[1], img1_jpg_start, img1_jpg_size);
    s_current_idx = 0;
    set_receiving_buffer();
    displaying_buffer = (uint8_t *) img1_jpg_start;
    displaying_len = img1_jpg_size;
}

void
app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(3000));
    ESP_LOGI(TAG, "Initializing...");

    init_frames();

    ESP_LOGI(TAG, "Starting...");

    uvc_device_config_t config = {
        .uvc_buffer = frames[0],
        .uvc_buffer_size = MAX_JPEG_SIZE,
        .start_cb = camera_start_cb,
        .fb_get_cb = camera_fb_get_cb,
        .fb_return_cb = camera_fb_return_cb,
        .stop_cb = camera_stop_cb,
        .cb_ctx = NULL,
    };
    ESP_ERROR_CHECK(uvc_device_config(0, &config));
    ESP_ERROR_CHECK(uvc_device_init());

    init_wifi_and_espnow();

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
