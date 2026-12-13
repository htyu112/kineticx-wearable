#pragma once

// Runs WiFi, the clock sync, the device-ping edge function and the waist-unit
// Bluetooth scan in a background task, so the screen never freezes while they
// wait on the network.
void cloudBegin();

bool cloudWifiConnected();
bool cloudTimeSynced();
