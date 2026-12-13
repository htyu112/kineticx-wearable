#pragma once

#include <Arduino.h>
#include <Wire.h>

enum class Orient : uint8_t { Portrait, LandscapeRight, LandscapeLeft };

// Looks for the Adafruit LSM6DSOX on the shared I2C bus. Without it, the KEY
// button (GPIO14) still flips between upright and sideways.
void orientationBegin(TwoWire& wire);
bool orientationHasImu();

// Call often. Returns true (and sets `out`) when the watch has settled into a
// new orientation, from the twist or from the KEY button.
bool orientationPoll(Orient& out);
