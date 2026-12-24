#include <M5Unified.h>
#include <esp_now.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "esp_wifi.h"
//#define CONFIG_ESP32_CAMERA_BOARD 1
//#define CONFIG_M5_CAMERA_A_BOARD 1
//#define CONFIG_M5_CAMERA_B_BOARD 1
#define CONFIG_M5_CAMERA_X_BOARD 1
//#define CONFIG_M5_CAMERA_F_BOARD 1
#include "cam_config.h"
#include "../../../common/camera_config.h"
#include "settings.h"

uint8_t receiverMAC[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
char MacAddress[SETTING_LENGTH] = "xx:xx:xx:xx:xx:xx";

int NumSettings = 1;
Settings AppSettings[] = {
  {"mac", MacAddress, "Receiver MAC Address", true},
};

extern bool macStringToArray(const char* str, uint8_t mac[6]);

void onSent(const uint8_t *mac_addr, esp_now_send_status_t status)
{
}

void init_camera()
{
  camera_config_t camera_config;

  camera_config.pin_reset = CAM_PIN_RESET;
  camera_config.pin_xclk = CAM_PIN_XCLK;
  camera_config.pin_sccb_sda = CAM_PIN_SIOD;
  camera_config.pin_sccb_scl = CAM_PIN_SIOC;
  camera_config.pin_d7 = CAM_PIN_D7;
  camera_config.pin_d6 = CAM_PIN_D6;
  camera_config.pin_d5 = CAM_PIN_D5;
  camera_config.pin_d4 = CAM_PIN_D4;
  camera_config.pin_d3 = CAM_PIN_D3;
  camera_config.pin_d2 = CAM_PIN_D2;
  camera_config.pin_d1 = CAM_PIN_D1;
  camera_config.pin_d0 = CAM_PIN_D0;
  camera_config.pin_vsync = CAM_PIN_VSYNC;
  camera_config.pin_href = CAM_PIN_HREF;
  camera_config.pin_pclk = CAM_PIN_PCLK;
  camera_config.xclk_freq_hz = CAM_XCLK_FREQ;
  camera_config.ledc_timer = LEDC_TIMER_0;
  camera_config.ledc_channel = LEDC_CHANNEL_0;
  camera_config.pixel_format = PIXFORMAT_RGB565;
  camera_config.frame_size = CAMERA_FRAMESIZE;
  camera_config.jpeg_quality = 31;
  camera_config.fb_count     = 2;
  camera_config.fb_location  = CAMERA_FB_IN_PSRAM;
  camera_config.grab_mode    = CAMERA_GRAB_LATEST;

  Wire.end();
  Wire1.end();

  esp_err_t err = esp_camera_init(&camera_config);
  if (err != ESP_OK) {
    Serial.println("esp_camera_init failed.");
    while(1);
  }
  Serial.println("esp_camera_init OK.");

  sensor_t *s = esp_camera_sensor_get();
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
}

void setup()
{
  M5.begin();
  Serial.begin(115200);
  delay(1000);
  Serial.println("EspCamTransmitter Camera: M5Camera");
  Serial.println("Press S to enter settings.");
  delay(3000);

  init_settings();
  if (!macStringToArray(MacAddress, receiverMAC)) {
    Serial.print("Invalid MAC Address: ");
    Serial.println(MacAddress);
    while (1)
      ;
  }
  Serial.print("Receiver MAC Address: ");
  Serial.printf("%2X:%2X:%2X:%2X:%2X:%2X\r\n", receiverMAC[0], receiverMAC[1], receiverMAC[2], receiverMAC[3], receiverMAC[4], receiverMAC[5]);

  Serial.println("Initializing...");

  init_camera();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  Serial.print("Local MAC Address: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("esp_now_init failed.");
    while (1)
      ;
  }
  Serial.println("esp_now_init OK.");

  esp_now_register_send_cb(onSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMAC, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  Serial.println("Started.");
}

void loop()
{
  static uint32_t last_frame = 0;

  const uint32_t FRAME_INTERVAL = 220;

  uint32_t now = millis();
  if (now - last_frame < FRAME_INTERVAL) return;
  last_frame = now;

  camera_fb_t *fb = esp_camera_fb_get();
  if (fb) {
    uint8_t *jpg_buf = nullptr;
    size_t   jpg_len = 0;

    if (frame2jpg(fb, 80, &jpg_buf, &jpg_len)) {
      const size_t CHUNK = 240;
      size_t offset = 0;
      uint8_t pkt[242];

      while (offset < jpg_len) {
        size_t chunk_len = min(CHUNK, jpg_len - offset);
        pkt[0] = (offset == 0) ? 0x01 : 0x00;
        pkt[1] = (uint8_t) chunk_len;
        memcpy(&pkt[2], jpg_buf + offset, chunk_len);
        esp_now_send(receiverMAC, pkt, chunk_len + 2);
        delay(2);
        offset += chunk_len;
      }
      pkt[0] = 0xFF;
      pkt[1] = 0;
      esp_now_send(receiverMAC, pkt, 2);
      free(jpg_buf);
      jpg_buf = nullptr;
    } else {
      if (jpg_buf) {
        free(jpg_buf);
        jpg_buf = nullptr;
      }
      delay(500);
    }
    esp_camera_fb_return(fb);
  }
  delay(CAMERA_INTERVAL);
  Serial.print(".");
}

int hexToNibble(char c)
{
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  return -1;
}

bool macStringToArray(const char* str, uint8_t mac[6])
{
  for (int i = 0; i < 6; i++) {
    int hi = hexToNibble(str[i * 3]);
    int lo = hexToNibble(str[i * 3 + 1]);
    if (hi < 0 || lo < 0) {
      return false;
    }
    mac[i] = (hi << 4) | lo;
    if (i < 5 && str[i * 3 + 2] != ':') {
      return false;
    }
  }
  return true;
}
