# Wrist unit firmware

Runs on a LilyGO T-Display-S3 Touch with an Adafruit 9-DoF IMU (#4517) and a piezo buzzer. Parts: [../docs/parts.md](../docs/parts.md).

## How it works

1. **Home** shows the time. Turn your wrist sideways to open the run picker.
2. **Run picker:** swipe or tap to spin the wheel, tap the middle run to pick it, then turn your wrist upright.
3. **ON YOUR MARKS**, then **SET** after a random 3.0 to 5.0 s (short beep), then **GO** after a random 1.5 to 2.5 s (long beep). The clock starts on the GO beep.
4. **Clock** counts up in hundredths. Tap the screen at the finish. Times round up to the next hundredth, the World Athletics rule for fully automatic timing.

The board's KEY button also flips between upright and sideways, so you can use it on a desk before the IMU is wired.

Runs are defined in `RUNS` in `src/ui.cpp`. Each run says where its clock starts (the GO beep, or the first gate for flying runs) and lists its gate distances. All timing values are in `src/config.h`.

## Wiring

- **IMU:** plug it into the board's built-in Qwiic port with a STEMMA QT cable. The firmware reads it on `Wire1` (SDA 43, SCL 44). Once it's mounted, set `IMU_SCREEN_X_AXIS/SIGN` and `IMU_SCREEN_Y_AXIS/SIGN` in `config.h` to match how it sits.
- **Buzzer:** one leg to GPIO1 on the left header, the other to GND.

## Build and flash

1. Install [PlatformIO](https://platformio.org/install/cli).
2. Copy `src/secrets.h.example` to `src/secrets.h` and fill in your WiFi. WiFi only sets the clock; everything else works offline. Set your timezone with `LOCAL_TZ` in `src/config.h`.
3. Plug the board in over USB-C and run `pio run -t upload` from this folder. If it won't connect, hold BOOT, tap RST, release BOOT, and try again.
4. `pio device monitor` (115200 baud) shows the boot log: touch chip, IMU, the data-format self-test, and clock sync.

## Preview the screens without the board

```
pio pkg install
tools/preview/build.sh <output folder>
```

This compiles the real screen code on a Mac and saves every screen as an image.

## Files

| File | What it does |
|---|---|
| `src/ui.cpp` | Screens, run picker, start sequence, clock (LVGL 8.3) |
| `src/display.cpp` | Screen and touch drivers |
| `src/orientation.cpp` | Wrist-turn detection from the IMU |
| `src/buzzer.cpp` | SET and GO beeps |
| `src/cloud.cpp` | WiFi, clock sync, scanning for the waist unit, and an optional KineticX server check-in |
| `src/imu_packet.h` | Data format the waist unit will send, with a self-test |
| `src/config.h` | Every adjustable value |
| `src/board_pins.h` | Pin map, from LilyGO's own examples |
