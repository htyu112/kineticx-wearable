#include "cloud.h"

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <time.h>

#include "config.h"
#include "secrets.h"

static volatile bool wifiUp = false;
static volatile bool timeSynced = false;

// Connectivity check only: device id + uptime to the live `device-ping` edge
// function. No workout data or calculations are sent yet; real telemetry
// waits on the waist unit's data shape.
static bool sendDevicePing() {
  WiFiClientSecure client;
  client.setInsecure();  // connectivity proof only; pin the Supabase cert before sending real data

  HTTPClient https;
  if (!https.begin(client, SUPABASE_DEVICE_PING_URL)) return false;
  https.addHeader("Content-Type", "application/json");
  https.addHeader("apikey", SUPABASE_ANON_KEY);
  https.addHeader("Authorization", String("Bearer ") + SUPABASE_ANON_KEY);

  String payload = String("{\"device_id\":\"") + DEVICE_ID + "\",\"uptime_ms\":" + millis() + "}";
  int status = https.POST(payload);
  https.end();
  return status == 200;
}

static void cloudTask(void*) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // Looks for the waist unit (the hub). Written for real hardware, still
  // unverified: nothing has advertised to it yet.
  BLEDevice::init("KineticX-Watch");
  BLEScan* scan = BLEDevice::getScan();
  scan->setActiveScan(true);

  uint32_t lastPing = 0, lastScan = 0, lastReconnect = millis();
  bool pingedOnce = false;

  for (;;) {
    uint32_t now = millis();
    wifiUp = (WiFi.status() == WL_CONNECTED);

    if (wifiUp) {
      if (!timeSynced) {
        configTzTime(LOCAL_TZ, NTP_SERVER);
        struct tm t;
        timeSynced = getLocalTime(&t, 10000);
        Serial.printf("Clock sync: %s\n", timeSynced ? "ok" : "failed, will retry");
      }
      if (!pingedOnce || now - lastPing > PING_INTERVAL_MS) {
        pingedOnce = true;
        lastPing = now;
        Serial.printf("device-ping: %s\n", sendDevicePing() ? "ok" : "failed");
      }
    } else if (now - lastReconnect > 10000) {
      lastReconnect = now;
      WiFi.reconnect();
    }

    if (now - lastScan > BLE_SCAN_INTERVAL_MS) {
      lastScan = now;
      BLEScanResults found = scan->start(BLE_SCAN_SECONDS, false);
      Serial.printf("BLE scan: %d device(s)\n", found.getCount());
      scan->clearResults();
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void cloudBegin() {
  // Core 0, away from the screen loop on core 1.
  xTaskCreatePinnedToCore(cloudTask, "cloud", 12288, nullptr, 1, nullptr, 0);
}

bool cloudWifiConnected() { return wifiUp; }
bool cloudTimeSynced() { return timeSynced; }
