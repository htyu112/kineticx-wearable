#pragma once

#include <Arduino.h>

// Passive piezo on PIN_BUZZER, driven with the ESP32's PWM (LEDC). Beeps start
// the instant buzzerBeep() is called and never block the screen.
void buzzerBegin();
void buzzerBeep(uint16_t freqHz, uint16_t durationMs);
void buzzerLoop();  // call every loop: ends the beep on time
