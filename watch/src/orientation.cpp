#include "orientation.h"

#include <Adafruit_LSM6DSOX.h>

#include "board_pins.h"
#include "config.h"

static Adafruit_LSM6DSOX imu;
static bool imuOk = false;

static Orient current = Orient::Portrait;   // what the screen shows
static Orient imuStable = Orient::Portrait; // what the sensor last settled on
static Orient candidate = Orient::Portrait;
static uint32_t candidateSince = 0;
static uint32_t lastImuRead = 0;

static bool lastButton = HIGH;
static uint32_t lastButtonChange = 0;

void orientationBegin(TwoWire& wire) {
  pinMode(PIN_BUTTON_2, INPUT_PULLUP);
  imuOk = imu.begin_I2C(LSM6DS_I2CADDR_DEFAULT, &wire) || imu.begin_I2C(0x6B, &wire);
  if (imuOk) {
    imu.setAccelRange(LSM6DS_ACCEL_RANGE_4_G);
    imu.setAccelDataRate(LSM6DS_RATE_104_HZ);
  }
  Serial.printf("Wrist IMU (LSM6DSOX): %s\n", imuOk ? "found" : "not found, KEY button only");
}

bool orientationHasImu() { return imuOk; }

static float axisValue(const sensors_event_t& a, int axis) {
  return axis == 0 ? a.acceleration.x : axis == 1 ? a.acceleration.y : a.acceleration.z;
}

// Reads gravity in the screen's plane and decides which way is down.
// Returns false when the screen is too flat (or the reading is ambiguous)
// to tell — in that case nothing changes.
static bool readImuOrientation(Orient& out) {
  sensors_event_t accel, gyro, temp;
  imu.getEvent(&accel, &gyro, &temp);
  float gx = IMU_SCREEN_X_SIGN * axisValue(accel, IMU_SCREEN_X_AXIS);
  float gy = IMU_SCREEN_Y_SIGN * axisValue(accel, IMU_SCREEN_Y_AXIS);
  if (sqrtf(gx * gx + gy * gy) < ORIENT_MIN_TILT) return false;

  if (fabsf(gy) > ORIENT_RATIO * fabsf(gx)) {
    out = Orient::Portrait;
    return true;
  }
  if (fabsf(gx) > ORIENT_RATIO * fabsf(gy)) {
    out = gx > 0 ? Orient::LandscapeRight : Orient::LandscapeLeft;
    return true;
  }
  return false;
}

bool orientationPoll(Orient& out) {
  uint32_t now = millis();

  // KEY button: each press flips upright <-> sideways. Lets the whole flow be
  // used on a desk, and before the sensor is wired on.
  bool b = digitalRead(PIN_BUTTON_2);
  if (b != lastButton && now - lastButtonChange > 40) {
    lastButtonChange = now;
    lastButton = b;
    if (b == LOW) {
      current = (current == Orient::Portrait) ? Orient::LandscapeRight : Orient::Portrait;
      out = current;
      return true;
    }
  }

  if (!imuOk || now - lastImuRead < 50) return false;
  lastImuRead = now;

  Orient reading;
  if (!readImuOrientation(reading)) return false;
  if (reading != candidate) {
    candidate = reading;
    candidateSince = now;
    return false;
  }
  if (now - candidateSince < ORIENT_HOLD_MS || candidate == imuStable) return false;

  imuStable = candidate;
  if (imuStable == current) return false;
  current = imuStable;
  out = current;
  return true;
}
