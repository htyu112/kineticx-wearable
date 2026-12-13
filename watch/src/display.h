#pragma once

#include <Arduino.h>

// Starts the panel, backlight, LVGL and the touch chip. Call after Wire.begin().
void displayBegin();

// Rotates the panel, LVGL and the touch mapping together.
// 0 = portrait (upright), 1 / 3 = landscape (turned one way or the other).
void displaySetRotation(uint8_t rotation);

bool displayTouchFound();
