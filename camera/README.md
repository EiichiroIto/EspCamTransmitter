# EspCamTransmitter
Video Transmitter using ESP-Now

ESP32のESP-NOWを使ってカメラ画像を別のESP32機に転送するプログラムです。

# camera
カメラ（送信側）の実装例です。

## atoms3rcam
AtomS3RCam の実装例です。

## m5camera
M5Camera(X) の実装例です。設定ファイルの修正により、A,B,Fなどにも対応するはずです。

# 受信側のMAC Address設定
受信側のデバイスのMAC AddressはSPIFFSの /config.txt に記録します。
シリアルコンソールで起動時に S を押すと設定を書き換えることができます。

