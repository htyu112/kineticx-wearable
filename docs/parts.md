# Parts list

Picked 2026-12-09, with two additions on 2026-12-10. Nothing bought yet. Prices are what sellers listed when checked and will vary.

| Part | Qty | Goes in | Why this one |
|---|---|---|---|
| LilyGO T-Display-S3 **Touch** (ESP32-S3, 1.9" 170x320 ST7789, CST816 touch, built-in LiPo charging) | 1 | Screen wrist | Tall, thin screen suits a wrist. Buy the Touch version; the plain T-Display-S3 has no touchscreen. About $24 to $39. |
| Adafruit LSM6DSOX + LIS3MDL 9-DoF IMU, STEMMA QT (#4517) | 3 | Screen wrist, second wrist, waist | Accelerometer and gyro up to 6.7 kHz, magnetometer up to 1000 Hz. Plugs in with one cable. |
| Adafruit ESP32-S3 Feather, 4MB Flash / 2MB PSRAM, STEMMA QT (#5477) | 1 | Waist | Same chip family as the wrist. IMU and battery plug in with no soldering, and it has a battery gauge. About $17 to $25. |
| Seeed XIAO ESP32-C3 | 1 | Second wrist (no screen) | About $5. Thumbnail-sized, with LiPo charging built in. IMU and battery have to be soldered. |
| LiPo battery, about 500 mAh | 1 | Waist | About $16. |
| STEMMA QT cable | 2 | Waist, screen wrist | The T-Display-S3 has a built-in Qwiic plug, so the IMU connects without soldering. About $1 each. |
| Passive piezo buzzer | 1 | Screen wrist | SET and GO beeps, on GPIO1. About $1. |

## Considered and left out

- **Wrist heart-rate sensor (PPG):** least accurate heart-rate option during sprinting, because arm motion swamps the signal. A chest strap is the answer if real-time heart rate is ever needed.
- **Wireless earbuds for the start commands:** the ESP32-S3 has Bluetooth LE only, with no Bluetooth Classic audio. Bluetooth audio also lags about 0.15 to 0.3 s, more than the 0.100 s false-start line.
- **XIAO ESP32-C3 for the waist:** cheaper and smaller, but the Feather needs no soldering and matches the wrist's chip.
