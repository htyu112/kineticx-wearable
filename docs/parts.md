# Parts

Nothing is bought yet. Prices are in USD unless marked CAD, checked December 2026.

## Wrist unit

| Part | Qty | Price | Notes |
|---|---|---|---|
| LilyGO T-Display-S3 Touch, soldered (H589) | 1 | $13.02 + $14.30 shipping to the US = $27.32 (LilyGO store) | ESP32-S3 with a 1.9" touchscreen and built-in battery charging. Battery plug is JST-GH 1.25 mm 2-pin. |
| Adafruit LSM6DSOX + LIS3MDL 9-DoF IMU (#4517) | 1 | $19.95 | Detects when you turn your wrist. |
| STEMMA QT cable (Adafruit #4210) | 1 | $0.95 | Plugs the IMU into the board's Qwiic port, no soldering. |
| Passive piezo buzzer | 1 | about $1 | SET and GO beeps. One leg to GPIO1, one to GND. |
| LiPo battery | 1 | not picked | Needs a JST-GH 1.25 mm 2-pin plug. |

Subtotal: about $49 with the board's shipping, plus the battery.

### Buying the wrist board

The listing must say all three:

1. **T-Display-S3.** Not the T-Display, S3 AMOLED, S3 Long or S3 Pro. Those are different boards, and this firmware won't run on them unchanged.
2. **Touch.** The plain version has no touchscreen.
3. **Soldered headers** (sometimes "welded pins"), so the buzzer wires push straight on.

Search text:

```
LILYGO T-Display-S3 Touch ESP32-S3 1.9 inch soldered
```

On LilyGO's store, pick Version **Touch Soldered [H589]**: $13.02 USD, plus $14.30 shipping to the US from the China warehouse ($27.32 total). There is currently no US warehouse option. The $9 default is the non-touch, non-soldered board. Amazon.ca has the Touch version at $42.94 CAD with faster shipping.

LilyGO says to flash it with a USB-A to USB-C cable; some C-to-C cables don't work.

## Waist unit

| Part | Qty | Price | Notes |
|---|---|---|---|
| Adafruit ESP32-S3 Feather, 4MB Flash / 2MB PSRAM (#5477) | 1 | $17.50 | Same chip family as the wrist. The IMU and battery plug in, no soldering. |
| Adafruit LSM6DSOX + LIS3MDL 9-DoF IMU (#4517) | 1 | $19.95 | Motion data, and later the magnetometer for the gates. |
| STEMMA QT cable (Adafruit #4210) | 1 | $0.95 | |
| LiPo battery, about 500 mAh | 1 | about $16 | Plugs into the Feather's JST port. |

Subtotal: about $54.

## Not picked yet

- Wrist battery
- A wrist strap and case
- A waist belt and case
