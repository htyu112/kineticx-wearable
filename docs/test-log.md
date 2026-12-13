# Test log

Every test so far, failures included. "Sim" is the Wokwi simulator, "Mac" is the preview tool in `watch/tools/preview/`, and "Build" is a PlatformIO compile.

| Date | Test | Where | Expected | Actual | Result |
|---|---|---|---|---|---|
| 2026-08-07 | Build with WiFi, Bluetooth and TLS | Build | Fits the app space | 1.71 MB, over the 1.31 MB default | Fail |
| 2026-08-07 | Same, with `huge_app.csv` | Build | Builds | 54% flash, 18% RAM | Pass |
| 2026-08-07 | Bluetooth scan for the waist unit | Sim | Finds a simulated device | Wokwi has no Bluetooth | Can't test |
| 2026-08-07 | Data-format self-test | Sim | Decodes the known packet | PASS | Pass |
| 2026-08-07 | Clock sync over WiFi | Sim | Real time on screen | Real time on screen | Pass |
| 2026-12-09 | Build for the T-Display-S3 | Build | Builds | 61.5% flash, 20.7% RAM | Pass |
| 2026-12-09 | Every screen renders | Mac | All widgets visible | Wrist icon invisible, side runs missing | Fail |
| 2026-12-09 | Same, after redrawing the icon and changing the font | Mac | All widgets visible | All visible | Pass |
| 2026-12-10 | Build with start sequence and buzzer | Build | Builds | 61.7% flash, 20.8% RAM | Pass |
| 2026-12-10 | Beep timing at the shortest delays | Mac | SET at +3.0 s, GO 1.5 s later | Same | Pass |
| 2026-12-10 | A tap stops the clock | Mac | Registers on the first touch reading | Registered on the first touch reading | Pass |

## Needs the real board

- Screen start-up on this panel revision
- Touch mapping when the screen is sideways
- Wrist-turn detection thresholds
- Piezo volume in the blocks
- Tap delay (touch is read every 30 ms)
- Bluetooth between wrist and waist
- WiFi
