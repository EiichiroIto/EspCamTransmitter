# EspCamTransmitter
Video Transmitter using ESP-Now

ESP32のESP Nowを使ってカメラ画像を別のESP32機に転送するプログラムです。

## camera
カメラ（送信側）の実装例です。

## display
ディスプレイ（受信側）の実装例です。

## common
ESP Nowでは送信側プログラムが受信側の MAC Address を知る必要があります。
受信側のMAC Address は common/camera_config.h に設定してください。

また、できるだけ遅延を減らすためにカメラの設定をQQVGA(160x120)にしています。
必要に応じて変更してください。

# 参考
https://zenn.dev/kinose/articles/45fe30ec43e4f5

ESP Nowでの送受信部分を参考にしています。

