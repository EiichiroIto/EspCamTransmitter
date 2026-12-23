#include <M5Unified.h>
#include <esp_now.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "esp_wifi.h"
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
  pinMode(POWER_GPIO_NUM, OUTPUT);
  digitalWrite(POWER_GPIO_NUM, LOW);
  delay(500);

  camera_config_t camera_config;

  camera_config.ledc_channel = LEDC_CHANNEL_0;
  camera_config.ledc_timer   = LEDC_TIMER_0;
  camera_config.pin_pwdn     = PWDN_GPIO_NUM;
  camera_config.pin_reset    = RESET_GPIO_NUM;
  camera_config.pin_xclk     = XCLK_GPIO_NUM;
  camera_config.pin_sccb_sda = SIOD_GPIO_NUM;
  camera_config.pin_sccb_scl = SIOC_GPIO_NUM;
  camera_config.pin_d7       = Y9_GPIO_NUM;
  camera_config.pin_d6       = Y8_GPIO_NUM;
  camera_config.pin_d5       = Y7_GPIO_NUM;
  camera_config.pin_d4       = Y6_GPIO_NUM;
  camera_config.pin_d3       = Y5_GPIO_NUM;
  camera_config.pin_d2       = Y4_GPIO_NUM;
  camera_config.pin_d1       = Y3_GPIO_NUM;
  camera_config.pin_d0       = Y2_GPIO_NUM;
  camera_config.pin_vsync    = VSYNC_GPIO_NUM;
  camera_config.pin_href     = HREF_GPIO_NUM;
  camera_config.pin_pclk     = PCLK_GPIO_NUM;
  camera_config.xclk_freq_hz = 20000000;
  camera_config.pixel_format = PIXFORMAT_RGB565;
  camera_config.frame_size   = CAMERA_FRAMESIZE;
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
  s->set_hmirror(s, 0);
}

void setup()
{
  M5.begin();
  Serial.begin(115200);
  delay(1000);
  Serial.println("EspCamTransmitter Camera: AtomS3RCam");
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
