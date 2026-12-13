#pragma once

#include <Arduino.h>

// Wire format for the waist unit's BLE IMU notify characteristic. This is a
// firmware-to-firmware contract, not the Supabase storage schema (that's
// deferred until real waist-unit data exists) — 28 bytes, fits a negotiated
// BLE MTU but exceeds the default 23-byte ATT MTU, so real hardware will need
// an MTU negotiation this struct doesn't handle itself.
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
