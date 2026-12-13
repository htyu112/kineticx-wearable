// KineticX wrist unit: LilyGO T-Display-S3 Touch.
// Screens: src/ui.cpp. Twist detection: src/orientation.cpp.
// Panel + touch: src/display.cpp. WiFi / device-ping / BLE: src/cloud.cpp.
// Start signal beeps: src/buzzer.cpp.

#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>

#include "board_pins.h"
#include "buzzer.h"
#include "cloud.h"
#include "display.h"
#include "imu_packet.h"
#include "orientation.h"
#include "ui.h"

// Checks that parseImuPacket() decodes the waist unit's wire format, using a
// known packet. Independent of Bluetooth. Result goes to the Serial Monitor.
static void runImuPacketSelfTest() {
  ImuPacket original = {42, 0.12f, -0.05f, 9.81f, 1.5f, -2.3f, 0.4f};
  uint8_t bytes[sizeof(ImuPacket)];
  memcpy(bytes, &original, sizeof(ImuPacket));

  ImuPacket decoded;
  bool ok = parseImuPacket(bytes, sizeof(bytes), decoded)
    && decoded.seq == original.seq
    && decoded.accelX == original.accelX && decoded.accelY == original.accelY && decoded.accelZ == original.accelZ
    && decoded.gyroX == original.gyroX && decoded.gyroY == original.gyroY && decoded.gyroZ == original.gyroZ;
  Serial.printf("IMU packet self-test: %s\n", ok ? "PASS" : "FAIL");
}

void setup() {
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  Serial.begin(115200);
  delay(200);

  Wire.begin(PIN_IIC_SDA, PIN_IIC_SCL);       // touch chip
  Wire1.begin(PIN_QWIIC_SDA, PIN_QWIIC_SCL);  // 9-DoF on the STEMMA QT plug
  displayBegin();
  buzzerBegin();
  orientationBegin(Wire1);
  uiBegin();

  runImuPacketSelfTest();
  cloudBegin();
}

void loop() {
  Orient o;
  if (orientationPoll(o)) uiOnOrientation(o);
  lv_timer_handler();
  buzzerLoop();
  delay(5);
}
