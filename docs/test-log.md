# Test log

Every test run, including failures. "Sim" means the Wokwi simulator; "Mac" means the preview tool in `watch/tools/preview/`.

| Date | Test | Where | Expected | Actual | Result |
|---|---|---|---|---|---|
| 2026-08-07 | Firmware builds with WiFi, Bluetooth and TLS | Build | Fits the app slot | 1.71 MB, over the 1.31 MB default slot | Fail |
| 2026-08-07 | Same, with the `huge_app.csv` partition table | Build | Builds clean | 54% flash, 18% RAM | Pass |
| 2026-08-07 | Server check-in: POST to the `device-ping` edge function | Real server | 200 response, and a matching entry in the server logs | 200, log timestamp and status matched the request | Pass |
| 2026-08-07 | Bluetooth scan for the waist unit | Sim | Finds a simulated device | Can't run: Wokwi has no Bluetooth | Not testable |
| 2026-08-07 | Motion packet self-test: encode a known packet, decode it | Sim | PASS and the same values back | PASS | Pass |
| 2026-08-07 | Clock sync from an internet time server | Sim | Real time shown on screen | Real time shown | Pass |
| 2026-12-09 | Firmware builds for the T-Display-S3 | Build | Builds clean | 61.5% flash, 20.7% RAM | Pass |
| 2026-12-09 | All screens render from the real code | Mac | Every widget visible | Twisting icon invisible, neighbouring runs missing (LVGL drops zoomed or rotated widgets) | Fail |
| 2026-12-09 | Same, after redrawing the icon as lines and using a smaller font | Mac | Every widget visible | All visible | Pass |
| 2026-12-09 | Server check-in still live | Real server | Function active | Active, version 8 | Pass |
| 2026-12-10 | Firmware builds with start sequence and buzzer | Build | Builds clean | 61.7% flash, 20.8% RAM | Pass |
| 2026-12-10 | Beep timing at the shortest delays | Mac | SET at +3.0 s, GO at +1.5 s after SET | SET +3.0 s, GO +1.5 s | Pass |
| 2026-12-10 | Tap registers as a gate crossing | Mac | Registers on the first touch reading | Registered on the first touch reading | Pass |

## Waiting on hardware

- Screen start-up on this exact panel revision
- Touch mapping when the screen is sideways
- Twist detection thresholds and sensor axes
- Piezo volume in the blocks
- Real tap delay (the screen reads touch every 30 ms)
- Bluetooth between wrist and waist, and how many connections the waist can hold
- WiFi on the real board
