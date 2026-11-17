// Buzzwiser v3 ESP hub, Revision A. See firmware/README.md for wiring and calibration.
#include <Arduino.h>
#include <TinyGPS++.h>
#include "Sensors.h"
#include "Settings.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Select ESP32 Dev Module for the classic ESP32-WROOM-32E."
#endif

TinyGPSPlus gps;
TinyGPSCustom gpRmcStatus(gps, "GPRMC", 2);
TinyGPSCustom gnRmcStatus(gps, "GNRMC", 2);
TinyGPSCustom gpGgaQuality(gps, "GPGGA", 6);
TinyGPSCustom gnGgaQuality(gps, "GNGGA", 6);
bool receivedNmea = false;
bool gpsHasFix = false;
uint32_t lastNmeaMs = 0;
uint32_t lastReportMs = 0;

void sendLine(const String& line) {
  Serial2.println(line);  // J9 pin 3, at the same baud as the GPS receiver.
  if (!settings::gpsUsesJ10Data) Serial.println(line);  // USB, module off carrier.
}

void updateGpsFix(TinyGPSCustom& field, bool isRmc) {
  if (!field.isUpdated()) return;
  const char* value = field.value();  // Consume this sentence's update exactly once.
  gpsHasFix = isRmc ? strcmp(value, "A") == 0
                    : value[0] >= '1' && value[0] <= '8' && value[1] == '\0';
}

void pollGps() {
  while (Serial2.available()) {
    if (gps.encode(static_cast<char>(Serial2.read()))) {
      receivedNmea = true;
      lastNmeaMs = millis();
      // Consume statuses in wire order. Several sentences can share one millis()
      // value; comparing their ages cannot reliably identify the latest status.
      updateGpsFix(gpRmcStatus, true);
      updateGpsFix(gnRmcStatus, true);
      updateGpsFix(gpGgaQuality, false);
      updateGpsFix(gnGgaQuality, false);
    }
  }
}

const char* gpsState() {
  constexpr uint32_t freshMs = 3000;
  if (!receivedNmea || millis() - lastNmeaMs > freshMs) return "no_nmea";
  // TinyGPSPlus retains the last coordinates when RMC is void or GGA quality is 0.
  // Fresh coordinates alone therefore do not prove that the receiver still has a fix.
  if (!gpsHasFix || !gps.location.isValid() || gps.location.age() > freshMs) return "no_fix";
  return "fix";
}

void addNumber(String& line, const char* key, double value, unsigned int digits) {
  line += ",\"";
  line += key;
  line += "\":";
  if (isfinite(value)) line += String(value, digits);
  else line += "null";
}

void report() {
  const SensorReadings s = readSensors();
  pollGps();
  const char* state = gpsState();
  const bool hasFix = strcmp(state, "fix") == 0;
  String line;
  line.reserve(320);
  line = "{\"uptime_s\":";
  line += millis() / 1000UL;
  addNumber(line, "temperature_c", s.temperatureC, 2);
  addNumber(line, "humidity_pct", s.humidityPct, 2);
  addNumber(line, "solar_v", s.solarV, 3);
  addNumber(line, "battery_v", s.batteryV, 3);
  addNumber(line, "hx711_counts", s.loadCounts, 0);
  addNumber(line, "mass_kg", s.massKg, 3);
  addNumber(line, "mic_rms_fs", s.micRmsFs, 5);
  line += ",\"gps\":\"";
  line += state;
  line += '"';
  addNumber(line, "latitude_deg", hasFix ? gps.location.lat() : NAN, 6);
  addNumber(line, "longitude_deg", hasFix ? gps.location.lng() : NAN, 6);
  line += '}';
  sendLine(line);
}

void setup() {
  if (!settings::gpsUsesJ10Data) Serial.begin(115200);
  Serial2.setRxBufferSize(1024);
  // Queue a complete report so 9600-baud transmission does not stall sampling.
  Serial2.setTxBufferSize(512);
  Serial2.begin(settings::gpsBaud, SERIAL_8N1, pins::gpsRx, pins::telemetryTx);
  pinMode(pins::pause, INPUT_PULLUP);
  beginSensors();
  sendLine("{\"device\":\"Buzzwiser ESP hub\",\"event\":\"started\"}");
  lastReportMs = millis();
}

void loop() {
  pollGps();
  pollSensors();
  const uint32_t now = millis();
  if (now - lastReportMs >= settings::reportIntervalMs) {
    lastReportMs = now;
    // J13 pin 2 connected to pin 4 pauses the five-second reports while held.
    if (digitalRead(pins::pause) == HIGH) report();
    resetSampleWindow();
  }
  delay(1);
}
