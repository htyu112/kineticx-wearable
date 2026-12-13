#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <time.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

#include "secrets.h"
#include "imu_packet.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

enum DeviceState {
  STATE_BOOT,
  STATE_WIFI_CONNECT,
  STATE_HOME,
  STATE_SYNCING,
  STATE_ERROR
};

DeviceState state = STATE_BOOT;

const unsigned long SYNC_INTERVAL_MS = 15000;
unsigned long lastSyncAttempt = 0;

BLEScan* bleScan;
const uint32_t BLE_SCAN_SECONDS = 3;

const char* NTP_SERVER = "pool.ntp.org";
const long GMT_OFFSET_SEC = 0;      // UTC — no timezone/DST handling yet, real watch will need a user-set timezone
const int DAYLIGHT_OFFSET_SEC = 0;
bool timeSynced = false;

void drawStatus(const char* line1, const String& line2 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.println(line2);
  display.display();
}

bool connectWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(250);
  }
  return WiFi.status() == WL_CONNECTED;
}

// Real NTP sync — Wokwi's simulated network reaches real NTP servers, so this
// is genuinely testable, unlike BLE. Non-fatal on failure: the watch still
// works without a synced clock, it just shows a placeholder.
bool syncTime() {
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
  struct tm timeinfo;
  return getLocalTime(&timeinfo, 10000);
}

String currentTimeString() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 0)) return "--:--";
  char buf[6];
  strftime(buf, sizeof(buf), "%H:%M", &timeinfo);
  return String(buf);
}

void drawHome() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println(currentTimeString());

  display.setTextSize(1);
  display.setCursor(0, 24);
  display.println(WiFi.localIP().toString());
  display.println(timeSynced ? "time synced" : "time unsynced");

  display.display();
}

// Fake payload standing in for real waist-unit IMU data until that device
// exists — this proves the WiFi -> Supabase leg of the pipeline works.
bool sendDevicePing() {
  if (WiFi.status() != WL_CONNECTED) return false;

  WiFiClientSecure client;
  client.setInsecure(); // Wokwi's simulated network has no cert store; fine for a connectivity proof

  HTTPClient https;
  if (!https.begin(client, SUPABASE_DEVICE_PING_URL)) return false;

  https.addHeader("Content-Type", "application/json");
  https.addHeader("apikey", SUPABASE_ANON_KEY);
  https.addHeader("Authorization", String("Bearer ") + SUPABASE_ANON_KEY);

  String payload = String("{\"device_id\":\"watch-sim-01\",\"uptime_ms\":") + millis() + "}";
  int status = https.POST(payload);
  https.end();

  return status == 200;
}

// Real BLE central scan code, compiles and targets real hardware — but
// Wokwi's own docs list Bluetooth as "not implemented" in its ESP32
// simulation feature table, so this cannot be exercised or verified in
// simulation. Untestable until real ESP32 hardware exists, not a TODO
// waiting on a fake peripheral (Wokwi has no simulated BLE radio at all,
// so a second simulated "waist unit" couldn't talk to this even if built).
void scanForWaistUnit() {
  BLEScanResults foundDevices = bleScan->start(BLE_SCAN_SECONDS, false);
  Serial.printf("BLE scan found %d device(s)\n", foundDevices.getCount());
  bleScan->clearResults();
}

// What IS verifiable in Wokwi: that parseImuPacket() correctly decodes the
// waist unit's wire format. Feeds a known ImuPacket through the same
// encode/decode path real BLE data will take, independent of BLE transport
// itself (which Wokwi can't simulate). Runs once at boot, output visible in
// the Serial Monitor.
void runImuPacketSelfTest() {
  ImuPacket original = { 42, 0.12f, -0.05f, 9.81f, 1.5f, -2.3f, 0.4f };
  uint8_t bytes[sizeof(ImuPacket)];
  memcpy(bytes, &original, sizeof(ImuPacket));

  ImuPacket decoded;
  bool ok = parseImuPacket(bytes, sizeof(bytes), decoded)
    && decoded.seq == original.seq
    && decoded.accelX == original.accelX && decoded.accelY == original.accelY && decoded.accelZ == original.accelZ
    && decoded.gyroX == original.gyroX && decoded.gyroY == original.gyroY && decoded.gyroZ == original.gyroZ;

  Serial.printf(
    "IMU packet self-test: %s | seq=%u accel=(%.2f,%.2f,%.2f) gyro=(%.2f,%.2f,%.2f)\n",
    ok ? "PASS" : "FAIL",
    decoded.seq, decoded.accelX, decoded.accelY, decoded.accelZ,
    decoded.gyroX, decoded.gyroY, decoded.gyroZ
  );
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 init failed");
    for (;;) delay(1000);
  }
  drawStatus("KineticX Watch", "booting...");

  runImuPacketSelfTest();

  BLEDevice::init("KineticX-Watch");
  bleScan = BLEDevice::getScan();
  bleScan->setActiveScan(true);

  state = STATE_WIFI_CONNECT;
}

void loop() {
  switch (state) {
    case STATE_BOOT:
      state = STATE_WIFI_CONNECT;
      break;

    case STATE_WIFI_CONNECT:
      drawStatus("Connecting WiFi...");
      if (connectWifi()) {
        drawStatus("Syncing time...");
        timeSynced = syncTime();
        state = STATE_HOME;
      } else {
        state = STATE_ERROR;
      }
      break;

    case STATE_HOME:
      drawHome();
      scanForWaistUnit();
      if (millis() - lastSyncAttempt > SYNC_INTERVAL_MS) {
        state = STATE_SYNCING;
      }
      break;

    case STATE_SYNCING: {
      drawStatus("Syncing...");
      lastSyncAttempt = millis();
      bool ok = sendDevicePing();
      drawStatus(ok ? "Sync OK" : "Sync failed");
      delay(1000);
      state = ok ? STATE_HOME : STATE_ERROR;
      break;
    }

    case STATE_ERROR:
      drawStatus("Error", "retrying...");
      delay(3000);
      state = STATE_WIFI_CONNECT;
      break;
  }

  delay(100);
}
