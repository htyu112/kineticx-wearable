# Watch Firmware (Wrist Unit)

Firmware for the wrist unit: a **LilyGO T-Display-S3 Touch** (ESP32-S3, 1.9"
170×320 color touchscreen) plus an **Adafruit LSM6DSOX + LIS3MDL 9-DoF (#4517)**
for twist detection. It shows the run-picker flow, syncs the clock, checks in
with Supabase, and scans for the waist unit (the Bluetooth hub).

Separate toolchain from the web app: C++ built with PlatformIO, flashed over USB.

## The screens

Signed off 2026-12-09.

| Screen | When | What it shows |
|---|---|---|
| A Home | upright | KINETICX, clock, date, a glowing watch icon that keeps twisting, "Turn sideways to pick a run" |
| B Run picker | turned sideways | KINETICX, a left/right wheel of runs inside a glowing yellow box, neighbours peeking, position dots, "PICK A RUN · tap, then turn upright" |
| C On your marks | upright again, with a run picked | run pill, ON YOUR MARKS, "Walk to your blocks and get set up." |
| E Set | 3.0–5.0 s after C (random) | run pill, SET, "Hold still.", short beep |
| F Go | 1.5–2.5 s after E (random) | full yellow GO flash, long beep. The clock's zero is taken in the same instant as the beep. |
| D Clock | 0.5 s after F | run pill, time counting up in hundredths, "Tap at the finish". Tap again when finished to run it again. |

Runs, in wheel order: 10/20/30 m acceleration, 10/20/30 m fly, 40 yd dash,
60 m sprint, 100 m sprint (`RUNS` in `src/ui.cpp`).

## Timing: one program for every run

The start sequence and the clock run entirely on the watch, with no internet and
no edge function. Edge functions only come in later, to save a finished time.

- SET = ON YOUR MARKS + 3.0 s + random 0–2.0 s.
- GO = SET + 1.5 s + random 0–1.0 s.
- Both delays come from `random()`, which uses the S3's hardware random-number
  generator. Every value is in `config.h`.

Every gate crossing comes in through the same function, `uiGateCrossed()`.
A run only states where its clock starts and lists its gate distances:

| Run | Clock starts | Clock stops | Gates (`gateM`) |
|---|---|---|---|
| Accel, 40 yd, 60 m, 100 m | GO beep | last gate | e.g. `{20}` |
| Fly | gate 1 (GO starts the run-in) | gate 2 | e.g. `{0, 10}` |
| Splits (not on the wheel yet) | GO beep | last gate, with a split at each earlier one | e.g. `{10, 20, 30, 60, 100}` |

Until the magnet gates exist, a tap on the screen stands in for "a gate was
crossed". It registers on finger-down and calls `uiGateCrossed()`, the same
function the waist unit's gate detection will call. Splits print to Serial.

Times display in hundredths, rounded up to the next 1/100 s (the World
Athletics fully-automatic timing rule): shown = ceil(µs / 10 000) / 100.
For example, 6 431 200 µs → 643.12 → **06.44**.

On the picker: swipe left/right or tap a peeking run to spin; tap the middle
run to pick it (its box glows brighter). Turning sideways again from C or D
reopens the wheel on the picked run.

## Files

- `src/ui.cpp`: the four screens and the flow between them (LVGL 8.3).
- `src/display.cpp`: panel (8-bit parallel ST7789 via Arduino_GFX), LVGL driver,
  touch chip (auto-detects CST816 or the early-board CST328), rotation.
- `src/orientation.cpp`: twist detection from the 9-DoF accelerometer. The
  board's **KEY button (GPIO14)** also flips upright ↔ sideways, so the whole
  flow works on a desk and before the sensor is wired.
- `src/buzzer.cpp`: passive piezo on GPIO1, driven by PWM. SET: 1.5 kHz,
  150 ms. GO: 2.7 kHz, 400 ms. Beeps never block the screen.
- `src/cloud.cpp`: background task for WiFi, clock sync (Alberta time,
  `LOCAL_TZ` in `src/config.h`), the `device-ping` check-in every 60 s, and a
  Bluetooth scan every 30 s.
- `src/config.h`: every tunable value (timezone, intervals, sensor mounting).
- `src/board_pins.h`: pin map, copied from LilyGO's own `pin_config.h`.
- `include/lv_conf.h`: LVGL settings and fonts.
- `tools/preview/`: renders the real screen code to images on a Mac (see below).
- `legacy_ssd1306/`: the previous Wokwi / one-color OLED version, kept for
  reference only (this folder has no git history).

## What's verified vs. not

- **Builds clean** for the T-Display-S3 (`pio run`): 61.7% flash, 20.8% RAM (2026-12-10).
- **Screens render correctly from the real code**: `tools/preview/build.sh`
  runs `src/ui.cpp` + LVGL on a Mac and saves each screen.
  - LVGL 8.3's software renderer drops widgets that use transform zoom or
    angle, so the twisting icon is redrawn as lines each frame and the
    neighbouring runs use a smaller font instead of being scaled.
- **Not verified until the board is in hand:**
  - the panel init on this exact screen revision;
  - how loud the piezo is in the blocks;
  - touch coordinate mapping in landscape (`TOUCH_DEBUG` in `config.h`
    prints raw points);
  - twist detection thresholds and sensor axes (`IMU_SCREEN_*` in `config.h`);
  - Bluetooth scanning;
  - WiFi on real hardware.

## What it sends to Supabase

Only the connectivity check: `{"device_id":"watch-s3-01","uptime_ms":…}` to the
live `device-ping` edge function (confirmed `ACTIVE`, v8, 2026-12-09), every
60 s. No workout data or calculations are sent yet; real telemetry waits on
the waist unit's data shape. The check-in runs in its own background task,
separate from the screens, so with the placeholder Supabase values it only
prints `device-ping: failed` to Serial. The request uses `setInsecure()`, which is fine
for a ping but must be replaced with a pinned certificate before real data
is sent.

## Setup

1. `src/secrets.h` (gitignored) needs `WIFI_SSID`, `WIFI_PASSWORD`,
   `SUPABASE_DEVICE_PING_URL`, `SUPABASE_ANON_KEY`. See `src/secrets.h.example`.
2. Install [PlatformIO](https://platformio.org/install/cli), then build:
   `pio run` (from this folder).
3. Flash: plug the T-Display-S3 in over USB-C, then `pio run -t upload`.
   If it won't connect, hold BOOT, tap RST, release BOOT, and retry.
4. Watch the log: `pio device monitor` (115200 baud). At boot it reports the
   touch chip, the IMU, the IMU packet self-test, clock sync and device-ping.

## Wiring

- **9-DoF sensor:** the T-Display-S3 has a built-in STEMMA QT / Qwiic plug
  (JST-SH 4-pin: GND, 3V, GPIO43, GPIO44, per LilyGO's pin map). The Adafruit
  #4517 connects with one STEMMA QT cable and no soldering. The firmware reads
  it on `Wire1` (SDA 43 / SCL 44), separate from the touch chip's bus (18/17).
  Once it's mounted, set `IMU_SCREEN_X_AXIS/SIGN` and `IMU_SCREEN_Y_AXIS/SIGN`
  in `config.h` so "down toward the bottom of the screen" reads as +Y.
- **Buzzer:** a passive piezo, with one leg to GPIO1 (left header) and the
  other to GND. GPIO1 isn't used by anything on the board (checked against
  LilyGO's pin table). The pin is `PIN_BUZZER` in `board_pins.h`.

## Previewing the screens without the board

```
pio pkg install                       # once, downloads LVGL etc.
tools/preview/build.sh /tmp/watch-render
```

This writes every screen (home, picker, marks, set, go, clock running and
finished) at 3× size. It uses the shortest random delays so the renders are
repeatable, and prints each beep's time.

## Out of scope

- **Wrist heart-rate sensor (PPG).** Decided against 2026-08-10: wrist PPG is
  the least accurate heart-rate option during sprinting. Heart rate comes
  from the smart ring, or a chest strap if real-time accuracy is ever needed.
  The wrist 9-DoF is for motion and twist only. Don't re-add PPG without
  revisiting that tradeoff.
