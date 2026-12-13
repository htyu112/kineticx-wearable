# Design decisions

Newest at the bottom. Each entry says what was chosen, why, and what it cost.

## 2026-08-07: PlatformIO and a simulator before any hardware

Wrote the first wrist firmware in Arduino C++ with PlatformIO, tested in the Wokwi ESP32 simulator against a stand-in SSD1306 screen. This let the screen logic, WiFi and clock be built before any parts were bought.

- WiFi + Bluetooth + TLS overflowed the default 1.3 MB app slot (1.71 MB needed). Switched to the `huge_app.csv` partition table, which gives one 3 MB app slot. Cost: no over-the-air updates for now.

## 2026-08-07: The simulator can't do Bluetooth, so test the data format instead

The plan was to simulate a fake waist unit over Bluetooth. Wokwi's own docs list Bluetooth as not implemented, so two simulated boards can't talk to each other. The earlier claim that the Bluetooth scan code was "real" was corrected to "compiles, unverified."

Instead, the motion data format was defined now: a 28-byte packet (sequence number, 3-axis accelerometer, 3-axis gyro) in `imu_packet.h`. A self-test at boot builds a known packet, decodes it, and prints PASS or FAIL. This proves the wrist reads the bytes correctly, separate from how they arrive.

Lesson: "compiles" and "verified" are different claims. Check what a simulator supports before saying something works in it.

## 2026-08-10: No heart-rate sensor on the wrist

Wrist optical heart rate is the least accurate option during sprinting, which is exactly when this device is used. A chest strap covers real-time heart rate if it's ever needed. The wrist stays a display, hub link and motion sensor.

## 2026-12-09: Boards picked, and the waist is the hub

Parts are in [parts.md](parts.md). The layout:

- Every motion-only unit (second wrist now, elbows and ankles later) connects to the **waist**, not the screen wrist.
- The waist turns their raw data into summary numbers (contact time, stride timing) and sends one stream to the wrist.
- Raw data isn't forwarded, because five streams through one link would run out of bandwidth.

Cost: the waist must hold about five Bluetooth connections, above the usual default of 3 to 4. That setting gets raised and tested on real hardware.

**Magnetometer rate:** distance moved between readings = speed x time between readings. At 10 m/s, 1000 Hz means 1 cm between readings, and 155 Hz means 6.5 cm. The 1000 Hz rate needs the ESP32 to read the magnetometer directly over I2C. Reading through the IMU's built-in sensor hub reportedly caps it near 104 Hz (from an ST forum post, not yet checked against the datasheet).

## 2026-12-09: Moved to the real screen, worked around a graphics bug

The firmware moved from the stand-in OLED to the T-Display-S3 with the LVGL 8.3 graphics library. A preview tool (`watch/tools/preview/`) compiles the real screen code on a Mac and saves each screen as an image, so screens can be checked without the board.

The first render showed a bug: LVGL 8.3's software renderer silently drops any widget with a zoom or rotation. The twisting watch icon was invisible and the neighbouring runs in the picker didn't show. Fixes: the icon is redrawn as lines every frame, and the neighbouring runs use a smaller font instead of a zoom. Both confirmed in the next render.

## 2026-12-10: Start sequence runs on the watch, with a piezo beep

- **No internet in the start or the clock.** A network round-trip adds unpredictable delay, and tracks often have no WiFi. Everything runs on the watch.
- **Random delays:** SET 3.0 to 5.0 s after ON YOUR MARKS, GO 1.5 to 2.5 s after SET, from the ESP32-S3's hardware random-number generator. Every value is in `config.h`.
- **Piezo buzzer, not earbuds:** see [parts.md](parts.md). If the piezo is too quiet in the blocks, the next step is a small I2S amplifier and speaker.
- **One timing program for every run.** A run lists where its clock starts (GO for blocks runs, gate 1 for flys) and its gate distances. Splits are just a longer list. Cost: every gate needs its own magnets, and gate detection needs a check, such as a time window per gate, so that one missed gate can't shift every gate after it.
- **Rounding:** times are rounded up to the next hundredth, the World Athletics rule for fully automatic timing. Example: 6.4312 s shows as 06.44.
