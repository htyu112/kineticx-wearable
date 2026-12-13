#pragma once

// ---- Identity / cloud ----
#define DEVICE_ID          "watch-s3-01"
#define PING_INTERVAL_MS   60000UL   // device-ping connectivity check
#define BLE_SCAN_INTERVAL_MS 30000UL // look for the waist unit
#define BLE_SCAN_SECONDS   3

// ---- Time ----
// POSIX timezone string. Default: Alberta (Mountain Time, with daylight saving).
#define LOCAL_TZ           "MST7MDT,M3.2.0,M11.1.0"
#define NTP_SERVER         "pool.ntp.org"

// ---- Start sequence ----
// SET  = ON YOUR MARKS + SET_MIN_MS + random(0..SET_RANDOM_MS)  -> 3.0-5.0 s
// GO   = SET + GO_MIN_MS + random(0..GO_RANDOM_MS)               -> 1.5-2.5 s later
#define SET_MIN_MS         3000
#define SET_RANDOM_MS      2000
#define GO_MIN_MS          1500
#define GO_RANDOM_MS       1000
#define GO_FLASH_MS        500       // how long the yellow GO screen shows before the clock

// ---- Buzzer tones (passive piezo; ~2.7 kHz is near most piezos' loudest point) ----
#define SET_TONE_HZ        1500
#define SET_TONE_MS        150
#define GO_TONE_HZ         2700
#define GO_TONE_MS         400

// ---- Twist detection (wrist 9-DoF sensor) ----
// How the sensor board sits relative to the screen. Screen axes, holding the
// watch upright (portrait): +X points to the screen's right edge, +Y points
// down toward the bottom of the screen. Each entry says which sensor axis
// (0 = x, 1 = y, 2 = z) lines up with that screen axis, and its sign.
// Set these once the sensor is physically mounted; see README.
#define IMU_SCREEN_X_AXIS  0
#define IMU_SCREEN_X_SIGN  1
#define IMU_SCREEN_Y_AXIS  1
#define IMU_SCREEN_Y_SIGN  1

#define ORIENT_MIN_TILT    4.0f   // m/s^2 of gravity in the screen's plane before we trust it
#define ORIENT_RATIO       1.5f   // one axis must beat the other by this much
#define ORIENT_HOLD_MS     350    // must stay that way this long before the screen flips

// ---- Display ----
// Newer T-Display-S3 panels need LilyGO's extra ST7789 init sequence.
#define LCD_EXTRA_INIT     1
// Print raw touch points to Serial, to check the touch mapping on real hardware.
#define TOUCH_DEBUG        0
