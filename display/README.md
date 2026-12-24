# EspCamTransmitter
Video Transmitter using ESP-NOW

ESP32のESP-NOWを使ってカメラ画像を別のESP32機に転送するプログラムです。

# display
ディスプレイ（受信側）の実装例です。

## atoms3r-lcd
AtomS3R によるLCD表示の実装例です。

platform.ini を修正すれば他のM5Stackでも動作させることができるはずです。

## atoms3r-uvc
AtomS3R によるUVC表示の実装例です。外部ビデオデバイスとして認識されます。
なお、ESP-IDFで作成されています。

## m5atom-serial
AtomLite の実装例です。PCにUSBシリアルを通じて base64 エンコードした画像を送り、Pythonスクリプトによって画面に表示するようになっています。

platform.ini を修正すれば他のESP32機器でも動作させることができるはずです。

