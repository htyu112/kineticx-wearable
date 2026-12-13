# KineticX Wearable

Sprint-timing wearables you build yourself: a wrist unit with a touchscreen and a waist unit that collects motion data. You buy the parts, flash this firmware, and time your runs.

**Status:** the wrist firmware builds and its screens render from the real code. No unit has been assembled yet. Parts are picked but not bought. See [docs/test-log.md](docs/test-log.md) for what is and isn't verified.

## What it does today

- **Start sequence on the wrist:** ON YOUR MARKS, then SET after a random 3.0 to 5.0 s, then GO after a random 1.5 to 2.5 s, with a beep on each.
- **Clock:** starts at the GO beep and shows hundredths, rounded up per the World Athletics fully automatic timing rule.
- **Run picker:** turn your wrist sideways to spin a wheel of runs, then turn it upright to start.
- **Gate stand-in:** until the magnet gates are built, a tap on the screen marks a gate crossing.

## Layout

| Unit | Board | Job |
|---|---|---|
| Wrist (screen) | LilyGO T-Display-S3 Touch + 9-DoF IMU | Start sequence, clock, run picker, display |
| Waist (hub) | Adafruit ESP32-S3 Feather + 9-DoF IMU | Collects the other sensors and sends one combined stream to the wrist |
| Second wrist, later elbows and ankles | Seeed XIAO ESP32-C3 + 9-DoF IMU | Motion only, sends to the waist |

The waist is the hub so that the screen wrist holds a single Bluetooth connection. Full parts list: [docs/parts.md](docs/parts.md).

## Repo

| Folder | Holds |
|---|---|
| [watch/](watch/) | Wrist firmware (PlatformIO, Arduino C++, LVGL). Build, flash and wiring steps are in its README. |
| [docs/decisions.md](docs/decisions.md) | Every design choice and why |
| [docs/parts.md](docs/parts.md) | Parts list |
| [docs/test-log.md](docs/test-log.md) | Every test run: expected, actual, pass or fail |

Waist firmware will go in `waist/` once the parts are in hand.

## Build and flash the wrist unit

1. Install [PlatformIO](https://platformio.org/install/cli).
2. Copy `watch/src/secrets.h.example` to `watch/src/secrets.h` and fill in your WiFi.
3. From `watch/`, run `pio run -t upload` with the T-Display-S3 plugged in over USB-C.

Details and troubleshooting: [watch/README.md](watch/README.md).

## License

[PolyForm Noncommercial 1.0.0](LICENSE.md). Free to build, use and change for personal, research and educational use. Selling it or using it in a commercial product needs a separate license.

Required Notice: Copyright 2026 KineticX (https://github.com/htyu112/kineticx-wearable)
