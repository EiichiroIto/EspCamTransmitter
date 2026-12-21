#include <M5Unified.h>
#include <esp_now.h>
#include <WiFi.h>
#include "esp_wifi.h"

#define MAX_JPEG_SIZE (30 * 1024)
static uint8_t jpeg_buf[MAX_JPEG_SIZE];
static size_t  jpeg_len   = 0;
static bool    jpeg_ready = false;

void onReceive(const uint8_t *mac_addr, const uint8_t *data, int len)
{
  if (len < 2) {
	return;
  }

  uint8_t flag      = data[0];
  uint8_t chunk_len = data[1];

  if (flag == 0x01) {
    jpeg_len   = 0;
    jpeg_ready = false;
  }
  if (flag == 0xFF) {
    jpeg_ready = true;
    return;
  }
  if (jpeg_len + chunk_len < MAX_JPEG_SIZE) {
    memcpy(jpeg_buf + jpeg_len, data + 2, chunk_len);
    jpeg_len += chunk_len;
  }
}

void setup()
{
  auto cfg = M5.config();
  cfg.internal_imu = false;
  M5.begin(cfg);
  Serial.begin(115200);
  delay(3000);
  Serial.println("Initializing...");
  M5.Display.setTextSize(2);
  M5.Display.println("Initializing...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  Serial.print("Local MAC Address: ");
  Serial.println(WiFi.macAddress());
  M5.Display.print("Local MAC Address: ");
  M5.Display.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failed.");
    while (1)
      ;
  }
  esp_now_register_recv_cb(onReceive);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  Serial.println("Started.");
  M5.Display.println("Started.");
}

void loop()
{
  M5.update();

  if (jpeg_ready) {
    jpeg_ready = false;
    M5.Display.drawJpg(jpeg_buf, jpeg_len, 0, 0);
  }
}
