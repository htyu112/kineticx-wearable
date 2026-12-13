#pragma once

// LilyGO T-Display-S3 Touch pin map, copied from LilyGO's own
// examples/factory/pin_config.h (github.com/Xinyuan-LilyGO/T-Display-S3).

#define PIN_POWER_ON   15   // must be HIGH for the screen to work on battery
#define PIN_LCD_BL     38

#define PIN_LCD_D0     39
#define PIN_LCD_D1     40
#define PIN_LCD_D2     41
#define PIN_LCD_D3     42
#define PIN_LCD_D4     45
#define PIN_LCD_D5     46
#define PIN_LCD_D6     47
#define PIN_LCD_D7     48

#define PIN_LCD_RES    5
#define PIN_LCD_CS     6
#define PIN_LCD_DC     7
#define PIN_LCD_WR     8
#define PIN_LCD_RD     9

#define PIN_BUTTON_1   0    // BOOT button
#define PIN_BUTTON_2   14   // KEY button: stands in for the twist (see orientation.cpp)
#define PIN_BAT_VOLT   4

// Touch chip I2C bus.
#define PIN_IIC_SCL    17
#define PIN_IIC_SDA    18

// Built-in STEMMA QT / Qwiic plug (JST-SH 4-pin: G, 3V, 43, 44, per LilyGO's
// pin map). The Adafruit 9-DoF plugs in here with one STEMMA QT cable.
#define PIN_QWIIC_SDA  43
#define PIN_QWIIC_SCL  44

// Passive piezo buzzer: GPIO1 (left header) to one leg, GND to the other.
#define PIN_BUZZER     1

#define PIN_TOUCH_INT  16
#define PIN_TOUCH_RES  21

// Panel size in its native (portrait) orientation.
#define LCD_NATIVE_W   170
#define LCD_NATIVE_H   320
