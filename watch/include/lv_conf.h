// LVGL 8.3 settings for the KineticX wrist unit. Anything not set here takes
// LVGL's own default (lv_conf_internal.h).
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0  // Arduino_GFX's draw16bitRGBBitmap handles byte order

// Use the normal heap (PSRAM-backed on the S3) instead of LVGL's fixed pool.
#define LV_MEM_CUSTOM 1

// LVGL's clock comes from Arduino's millis().
#define LV_TICK_CUSTOM 1
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

// Fonts the four watch screens use (Montserrat stands in for Inter for now).
#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_26 1
#define LV_FONT_MONTSERRAT_30 1
#define LV_FONT_MONTSERRAT_44 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_LOG 0

#endif
