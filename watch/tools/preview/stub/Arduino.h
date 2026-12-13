// Desktop stand-in for Arduino.h, just enough for src/ui.cpp + LVGL to run on a Mac.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
extern uint32_t g_now;  // fake clock, advanced by preview.cpp
static inline uint32_t millis(void) { return g_now; }
static inline uint32_t micros(void) { return g_now * 1000u; }
#ifdef __cplusplus
}
#include <stdio.h>
#include <stdarg.h>
bool getLocalTime(struct tm* info, uint32_t ms = 5000);
// Deterministic for renders: always the low end of the range.
static inline long random(long lo, long) { return lo; }
struct SerialStub {
  int printf(const char* f, ...) { va_list a; va_start(a, f); int n = vprintf(f, a); va_end(a); return n; }
};
static SerialStub Serial;
#endif
