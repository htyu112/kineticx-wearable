#include "buzzer.h"

#include "board_pins.h"

static const uint8_t BUZZER_CHANNEL = 0;
static uint32_t stopAt = 0;

void buzzerBegin() {
  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZER_CHANNEL);
  ledcWriteTone(BUZZER_CHANNEL, 0);
}

void buzzerBeep(uint16_t freqHz, uint16_t durationMs) {
  ledcWriteTone(BUZZER_CHANNEL, freqHz);
  stopAt = millis() + durationMs;
  if (stopAt == 0) stopAt = 1;
}

void buzzerLoop() {
  if (stopAt && (int32_t)(millis() - stopAt) >= 0) {
    ledcWriteTone(BUZZER_CHANNEL, 0);
    stopAt = 0;
  }
}
