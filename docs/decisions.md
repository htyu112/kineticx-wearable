# Design decisions

Why the wrist and waist units are built the way they are, oldest first.

## August 2026

The firmware is Arduino C++ built with PlatformIO. The first version ran in the Wokwi simulator on a stand-in screen, so the logic could be written before any parts were chosen. WiFi, Bluetooth and TLS together didn't fit the default 1.3 MB app space, so the project uses the `huge_app.csv` partition table, which gives up over-the-air updates for now.

Wokwi can't simulate Bluetooth, so the wrist-to-waist link couldn't be tested there. Instead the data format was fixed early: a 28-byte packet with a sequence number and 3-axis accelerometer and gyro readings (`imu_packet.h`). A self-test at boot encodes a known packet and decodes it again, so the wrist's side of the link is proven before the waist exists.

The wrist has no heart-rate sensor. Optical heart rate at the wrist is least accurate during hard, fast arm movement, which is exactly what sprinting is. A chest strap is the better option if heart rate is ever needed.

## December 2026

The wrist board is the LilyGO T-Display-S3 Touch, for its tall, narrow screen and built-in battery charging. The waist board is the Adafruit ESP32-S3 Feather: the same chip family, and the sensor and battery plug in without soldering. Both carry the same 9-DoF IMU.

The waist is the hub. Any motion sensors added later connect to the waist, which turns their raw data into summary numbers and sends one stream to the wrist. The wrist then only ever holds one Bluetooth connection.

The magnetometer should be read directly over I2C, not through the IMU's built-in sensor hub. At 10 m/s, 1000 readings a second means 1 cm between readings. The sensor hub reportedly caps it near 104 readings a second (an ST forum figure, not yet checked against the datasheet), which would be about 10 cm.

The start sequence and the clock run entirely on the watch. A network round-trip would add unpredictable delay, and most tracks have no WiFi anyway.

The start beeps come from a piezo buzzer, not earbuds. The ESP32-S3 only has Bluetooth LE, which can't stream audio to earbuds. Bluetooth audio would also lag 0.15 to 0.3 s, longer than the 0.100 s reaction time that counts as a false start.

Every run uses one timing program. A run is a start point plus a list of gate distances, so splits are just a longer list. Each gate will need its own magnets, and gate detection will need a time window per gate so one missed gate can't shift the rest.

The LVGL 8.3 graphics library drops any widget that is zoomed or rotated when rendering in software. The preview tool caught this: the turning-wrist icon was invisible. The icon is now drawn as lines each frame, and the runs on either side of the picker use a smaller font instead of a zoom.
