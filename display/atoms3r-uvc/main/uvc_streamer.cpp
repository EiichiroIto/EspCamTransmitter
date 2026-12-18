#include "uvc_streamer.h"

#include <stdlib.h>
#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "uvc_streamer";

UvcStreamer::UvcStreamer(const uint8_t *jpeg_data, size_t jpeg_data_len)
    : jpeg_data_(jpeg_data), jpeg_data_len_(jpeg_data_len)
{
}

UvcStreamer::~UvcStreamer()
{
    free(uvc_buffer_);
    uvc_buffer_ = nullptr;
}

void UvcStreamer::camera_stop_cb(void *cb_ctx)
{
    (void)cb_ctx;
    ESP_LOGI(TAG, "camera stop");
}

esp_err_t UvcStreamer::camera_start_cb(uvc_format_t format, int width, int height, int rate, void *cb_ctx)
{
    (void)cb_ctx;
    ESP_LOGI(TAG, "camera start: format=%d width=%d height=%d rate=%d", (int)format, width, height, rate);
    return ESP_OK;
}

void UvcStreamer::camera_fb_return_cb(uvc_fb_t *fb, void *cb_ctx)
{
    (void)fb;
    (void)cb_ctx;
    // Nothing to do: frames are owned by the pre-encoded frame store.
}

uvc_fb_t *UvcStreamer::camera_fb_get_cb(void *cb_ctx)
{
    auto *self = static_cast<UvcStreamer *>(cb_ctx);
    if (self == nullptr) {
        return nullptr;
    }
    return self->fbGet();
}

uvc_fb_t *UvcStreamer::fbGet()
{
    uint64_t now_us = esp_timer_get_time();
    memset(&fb_, 0, sizeof(fb_));
    fb_.buf = const_cast<uint8_t *>(jpeg_data_);
    fb_.len = jpeg_data_len_;
    fb_.width = kFrameWidth;
    fb_.height = kFrameHeight;
    fb_.format = UVC_FORMAT_JPEG;
    fb_.timestamp.tv_sec = now_us / 1000000ULL;
    fb_.timestamp.tv_usec = now_us % 1000000ULL;

    return &fb_;
}

esp_err_t UvcStreamer::start()
{
    uvc_buffer_ = static_cast<uint8_t *>(malloc(jpeg_data_len_));
    if (uvc_buffer_ == nullptr) {
        ESP_LOGE(TAG, "Failed to allocate UVC buffer");
        return ESP_ERR_NO_MEM;
    }

    uvc_device_config_t config = {
        .uvc_buffer = uvc_buffer_,
        .uvc_buffer_size = jpeg_data_len_,
        .start_cb = camera_start_cb,
        .fb_get_cb = camera_fb_get_cb,
        .fb_return_cb = camera_fb_return_cb,
        .stop_cb = camera_stop_cb,
        .cb_ctx = this,
    };

    esp_err_t err = uvc_device_config(0, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uvc_device_config failed: %s", esp_err_to_name(err));
        return err;
    }

    err = uvc_device_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "uvc_device_init failed: %s", esp_err_to_name(err));
        return err;
    }

    return ESP_OK;
}

