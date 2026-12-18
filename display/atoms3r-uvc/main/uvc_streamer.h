#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "usb_device_uvc.h"

// Frame dimensions for the UVC stream.
// The test card image must match these dimensions.
static constexpr int kFrameWidth = 320;
static constexpr int kFrameHeight = 240;

// Maximum recommended JPEG file size in bytes.
// Larger images may cause buffer allocation failures or slow transfers.
static constexpr size_t kMaxJpegSize = 50 * 1024;

/**
 * Streams a static JPEG image over USB Video Class (UVC).
 *
 * This class provides a simple way to output a pre-encoded JPEG image
 * as a USB webcam feed. The image is displayed as a static frame.
 *
 * Requirements for the JPEG image:
 * - Dimensions: 320x240 pixels (must match kFrameWidth x kFrameHeight)
 * - Format: Baseline JPEG (not progressive)
 * - Size: Under 50KB recommended (see kMaxJpegSize)
 * - The image data must remain valid for the lifetime of this object
 */
class UvcStreamer {
public:
    /**
     * Construct a streamer for a single JPEG image.
     *
     * @param jpeg_data  Pointer to JPEG-encoded image data.
     *                   Must remain valid while streaming.
     * @param jpeg_data_len  Size of the JPEG data in bytes.
     */
    UvcStreamer(const uint8_t *jpeg_data, size_t jpeg_data_len);

    ~UvcStreamer();

    // Non-copyable
    UvcStreamer(const UvcStreamer &) = delete;
    UvcStreamer &operator=(const UvcStreamer &) = delete;

    /**
     * Start streaming the image over UVC.
     *
     * Allocates an internal buffer for the UVC stack.
     *
     * @return ESP_OK on success, or an error code on failure.
     */
    esp_err_t start();

private:
    static void camera_stop_cb(void *cb_ctx);
    static esp_err_t camera_start_cb(uvc_format_t format, int width, int height, int rate, void *cb_ctx);
    static void camera_fb_return_cb(uvc_fb_t *fb, void *cb_ctx);
    static uvc_fb_t *camera_fb_get_cb(void *cb_ctx);

    uvc_fb_t *fbGet();

    const uint8_t *jpeg_data_;
    size_t jpeg_data_len_;
    uint8_t *uvc_buffer_ = nullptr;
    uvc_fb_t fb_{};
};

