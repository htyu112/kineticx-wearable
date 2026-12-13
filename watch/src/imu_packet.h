#pragma once

#include <Arduino.h>

// Wire format for the waist unit's motion data, sent to the wrist as a BLE
// notification. 28 bytes is more than the default 23-byte ATT MTU, so the
// connection has to negotiate a larger MTU; this struct doesn't do that itself.
struct ImuPacket {
  uint32_t seq;
  float accelX, accelY, accelZ; // g
  float gyroX, gyroY, gyroZ;    // deg/s
};

inline bool parseImuPacket(const uint8_t* data, size_t len, ImuPacket& out) {
  if (data == nullptr || len < sizeof(ImuPacket)) return false;
  memcpy(&out, data, sizeof(ImuPacket));
  return true;
}
