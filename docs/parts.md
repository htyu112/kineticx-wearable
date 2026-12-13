# Parts

Nothing is bought yet. Prices are in USD unless marked CAD, checked December 2026.

## Wrist unit

| Part | Qty | Price | Notes |
|---|---|---|---|
| LilyGO T-Display-S3 Touch | 1 | $24 to $39, by seller | ESP32-S3 with a 1.9" touchscreen and built-in battery charging. Get the Touch version; the plain T-Display-S3 has no touchscreen. |
| Adafruit LSM6DSOX + LIS3MDL 9-DoF IMU (#4517) | 1 | $19.95 | Detects when you turn your wrist. |
| STEMMA QT cable (Adafruit #4210) | 1 | $0.95 | Plugs the IMU into the board's Qwiic port, no soldering. |
| Passive piezo buzzer | 1 | about $1 | SET and GO beeps. One leg to GPIO1, one to GND. |
| LiPo battery | 1 | not picked | |

Subtotal: $46 to $61, plus the battery.

### Buying the wrist board

The listing must say all three:

1. **T-Display-S3.** Not the T-Display, S3 AMOLED, S3 Long or S3 Pro. Those are different boards, and this firmware won't run on them unchanged.
2. **Touch.** The plain version has no touchscreen.
3. **Soldered headers** (sometimes "welded pins"), so the buzzer wires push straight on.

Search text:

```
LILYGO T-Display-S3 Touch ESP32-S3 1.9 inch soldered
```

About $50 CAD on Amazon.ca. LilyGO's own store and its AliExpress store are usually cheaper but slower to ship.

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
