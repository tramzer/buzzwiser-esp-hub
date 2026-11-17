// Exercise the actual sketch and sensor implementation with controlled driver inputs.
// Each case runs in a fresh process so firmware globals start as they do at reset.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include "BuzzwiserHub.ino"
#include "Sensors.cpp"

void require(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}
void near(double value, double expected, double tolerance = 0.00001) {
  require(std::isfinite(value) && std::abs(value - expected) <= tolerance, "wrong numeric reading");
}
void state(const char* expected) { require(std::strcmp(gpsState(), expected) == 0, expected); }

void sentence(const std::string& body, bool validChecksum = true) {
  uint8_t checksum = 0;
  for (char c : body) checksum ^= static_cast<uint8_t>(c);
  if (!validChecksum) checksum ^= 0xff;
  const char hex[] = "0123456789ABCDEF";
  const std::string wire = "$" + body + "*" + hex[checksum >> 4] + hex[checksum & 15] + "\r\n";
  for (char c : wire) Serial2.incoming.push_back(c);
  pollGps();
}
void gga(const std::string& talker = "GP", const std::string& quality = "1", bool checksum = true) {
  sentence(talker + "GGA,123519,4807.038,N,01131.000,E," + quality + ",08,0.9,545.4,M,46.9,M,,", checksum);
}
void rmc(const std::string& talker = "GP", const std::string& status = "A") {
  sentence(talker + "RMC,123519," + status + ",4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W");
}
void hx(int32_t value, bool complete = true) {
  const uint32_t raw = static_cast<uint32_t>(value) & 0xffffff;
  fake::hxBits.push_back(LOW);
  for (int bit = 23; bit >= 0; --bit) fake::hxBits.push_back((raw >> bit) & 1);
  fake::hxBits.push_back(complete ? HIGH : LOW);
  pollSensors();
}
void printReport() {
  report();
  std::cout << "JSON " << Serial2.lines.back() << '\n';
}

void gpsGgaLoss() {
  gga(); state("fix");
  delay(100);
  gga("GP", "0"); state("no_fix");
  printReport();
  gga("GN"); state("fix");
  gga("GN", "0"); state("no_fix");
}
void gpsRmcLoss() {
  rmc(); state("fix");
  delay(100); rmc("GP", "V"); state("no_fix");
  delay(100); rmc("GN"); state("fix");
  delay(100); rmc("GN", "V"); state("no_fix");
}
void gpsSentenceOrder() {
  // Several sentences often arrive in one UART poll, with the same millis() value.
  rmc("GP"); rmc("GN", "V"); state("no_fix");
  rmc("GP"); state("fix");
  rmc("GP", "V"); gga("GN"); state("fix");
  gga("GP", "0"); state("no_fix");
}
void gpsChecksum() {
  gga("GP", "1", false); state("no_nmea");
  gga(); state("fix");
  delay(100); gga("GP", "0", false); state("fix");
  gga("GP", "0"); state("no_fix");
}
void gpsFreshness() {
  gga(); delay(3001); state("no_nmea");
  sentence("GPGSV,1,1,00"); state("no_fix");
  rmc(); state("fix");
  near(gps.location.lat(), 48.1173);
  near(gps.location.lng(), 11.5166666667);
  printReport();
}
void gpsRollover() {
  fake::setMs(UINT32_MAX - 1000);
  gga(); delay(1500); state("fix");
  delay(1501); state("no_nmea");
}
void shtRecovery() {
  beginSensors();
  fake::shtPresent = false;
  auto r = readSensors();
  require(std::isnan(r.temperatureC) && std::isnan(r.humidityPct), "missing SHT must be null");
  fake::shtPresent = true;
  r = readSensors(); near(r.temperatureC, 24.5); near(r.humidityPct, 61.25);
  fake::shtReadOk = false;
  r = readSensors();
  require(std::isnan(r.temperatureC) && std::isnan(r.humidityPct), "failed SHT read must be null");
  fake::shtReadOk = true;
  r = readSensors(); near(r.temperatureC, 24.5);
  require(fake::shtBegins == 3, "SHT must retry after disconnect/read failure");
}
void loadCounts() {
  beginSensors();
  hx(420000); hx(-120000);
  hx(8388607); hx(-8388608); hx(123456, false);
  auto r = readSensors();
  if (settings::loadCellEnabled) near(r.loadCounts, 150000);
  else require(std::isnan(r.loadCounts), "disabled scale must be null");
  resetSampleWindow();
  require(std::isnan(readSensors().loadCounts), "new window must not reuse scale readings");
}
void loadCalibration() {
  beginSensors(); hx(540000);
  auto r = readSensors();
  if (settings::loadCellEnabled && settings::countsPerKg != 0.0) {
    const double expected = settings::countsPerKg > 0 ? 2.0 : -2.0;
    near(r.massKg, expected);
  } else require(std::isnan(r.massKg), "uncalibrated/disabled scale must be null");
}
void loadMissing() {
  beginSensors();
  const size_t before = fake::writes.size();
  for (int i = 0; i < 10; ++i) pollSensors();
  require(fake::writes.size() == before, "not-ready HX711 must not be clocked");
  require(std::isnan(readSensors().loadCounts), "not-ready scale must be null");
  fake::levels[pins::loadData] = LOW;
  pollSensors();
  require(std::isnan(readSensors().loadCounts), "stuck-low HX711 must be rejected");
}
void hxReset() {
  beginSensors();
  if (!settings::loadCellEnabled) return;
  bool reset = false;
  uint64_t highAt = 0;
  for (const auto& w : fake::writes) if (w.pin == pins::loadClock) {
    if (w.value == HIGH) highAt = w.us;
    else if (highAt && w.us - highAt >= 60) reset = true;
  }
  require(reset, "HX711 must reset its serial/gain state after an ESP32-only restart");
  require(fake::levels[pins::loadClock] == LOW, "HX711 clock must finish low");
}
void adcScaling() {
  beginSensors();
  fake::adcMv[pins::solarSense] = 1650;
  fake::adcMv[pins::batterySense] = 2800;
  auto r = readSensors(); near(r.solarV, 4.95);
  if (settings::revisionABatterySense) {
    near(r.batteryV, 4.2);
    require(fake::levels[pins::batteryEnable] == LOW, "divider must be off after sampling");
  } else {
    require(std::isnan(r.batteryV), "original drawing must not report battery voltage");
    for (auto& w : fake::writes) require(w.pin != pins::batteryEnable, "disabled divider must not be driven");
    require(std::count(fake::adcReads.begin(), fake::adcReads.end(), pins::batterySense) == 0,
            "disabled battery input must not be measured");
  }
  printReport();
}
void microphone() {
  beginSensors();
  int32_t frames[64][2]{};
  const int channel = settings::microphoneUsesRightSlot ? 1 : 0;
  for (size_t i = 0; i < 64; ++i) {
    // -0.75 and -0.25 full scale: DC -0.5, AC RMS 0.25. Other slot is silent.
    const int32_t sample = i % 2 ? -2097152 : -6291456;
    const uint32_t packed = (static_cast<uint32_t>(sample) << 8) | 0xa5;
    std::memcpy(&frames[i][channel], &packed, sizeof(packed));
  }
  std::vector<char> bytes(sizeof(frames));
  std::memcpy(bytes.data(), frames, sizeof(frames));
  fake::audio.push_back(bytes);
  pollSensors();
  const auto r = readSensors();
  if (settings::microphoneEnabled) near(r.micRmsFs, 0.25);
  else require(std::isnan(r.micRmsFs), "disabled mic must be null");
  resetSampleWindow();
  require(std::isnan(readSensors().micRmsFs), "new window must not reuse microphone samples");
}
void microphoneFailure() {
  fake::micBeginOk = false;
  beginSensors(); pollSensors();
  require(std::isnan(readSensors().micRmsFs), "failed mic initialization must be null");
}
void loopPause() {
  setup();
  require(Serial.started == !settings::gpsUsesJ10Data, "wrong USB console mode");
  require(Serial2.rx == (settings::gpsUsesJ10Data ? 3 : 16) && Serial2.tx == 17, "wrong UART wiring");
  require(Serial2.baud == settings::gpsBaud, "wrong GPS/telemetry baud");
  Serial.lines.clear(); Serial2.lines.clear();
  fake::levels[pins::pause] = LOW;
  delay(settings::reportIntervalMs); loop();
  require(Serial2.lines.empty(), "held button must pause reports");
  fake::levels[pins::pause] = HIGH;
  delay(settings::reportIntervalMs); loop();
  require(Serial2.lines.size() == 1, "released button must resume reports");
  require(Serial.lines.size() == (settings::gpsUsesJ10Data ? 0 : 1), "wrong console destination");
  std::cout << "JSON " << Serial2.lines.back() << '\n';
}
void reportRollover() {
  setup(); Serial2.lines.clear();
  fake::setMs(UINT32_MAX - 1000); lastReportMs = millis();
  delay(settings::reportIntervalMs); loop();
  require(Serial2.lines.size() == 1, "reports must continue across millis rollover");
}

int main(int argc, char** argv) {
  const std::pair<const char*, void(*)()> cases[] = {
    {"gps_gga_loss", gpsGgaLoss}, {"gps_rmc_loss", gpsRmcLoss},
    {"gps_sentence_order", gpsSentenceOrder}, {"gps_checksum", gpsChecksum},
    {"gps_freshness", gpsFreshness}, {"gps_rollover", gpsRollover},
    {"sht_recovery", shtRecovery}, {"load_counts", loadCounts},
    {"load_calibration", loadCalibration}, {"load_missing", loadMissing},
    {"hx_reset", hxReset}, {"adc_scaling", adcScaling},
    {"microphone", microphone}, {"microphone_failure", microphoneFailure},
    {"loop_pause", loopPause}, {"report_rollover", reportRollover},
  };
  try {
    for (const auto& c : cases) if (argc == 2 && std::strcmp(argv[1], c.first) == 0) {
      c.second(); std::cout << "PASS " << c.first << '\n'; return 0;
    }
    throw std::runtime_error("select a known test case");
  } catch (const std::exception& e) {
    std::cerr << "FAIL " << (argc > 1 ? argv[1] : "argument") << ": " << e.what() << '\n';
    return 1;
  }
}
