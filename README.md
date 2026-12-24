# EspCamTransmitter
Video Transmitter using ESP-NOW

ESP32のESP-NOWを使ってカメラ画像を別のESP32機に転送するプログラムです。

## camera
カメラ（送信側）の実装例です。

## display
ディスプレイ（受信側）の実装例です。

## common
できるだけ遅延を減らすためにカメラの設定をQQVGA(160x120)にしています。
必要に応じて common/camera_config.h を変更してください。

# 参考
https://zenn.dev/kinose/articles/45fe30ec43e4f5

ESP-NOWでの送受信部分を参考にしています。
