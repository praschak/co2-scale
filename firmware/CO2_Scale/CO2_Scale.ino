#include <Arduino.h>
#include <HX711.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "ScaleLogic.h"
#include "WebPage.h"

#if __has_include("wifi_config.local.h")
#include "wifi_config.local.h"
#define CO2_WIFI_CONFIGURED 1
#else
#define CO2_WIFI_CONFIGURED 0
#endif

using ScaleLogic::Calibration;
using ScaleLogic::RawWindow;
using ScaleLogic::References;
using ScaleLogic::State;

constexpr uint8_t DT_PIN = 22;
constexpr uint8_t SCK_PIN = 23;
constexpr uint32_t SAMPLE_INTERVAL_MS = 250;
constexpr uint32_t PUBLISH_INTERVAL_MS = 1000;
constexpr uint32_t SENSOR_TIMEOUT_MS = 1500;
constexpr int32_t STABLE_MAX_SPAN = 1500;
constexpr float SMOOTHING_ALPHA = 0.25f;
constexpr float LARGE_STEP_RAW = 10000.0f;
constexpr uint32_t CONFIG_VERSION = 1;
constexpr float NOMINAL_CO2_G = 2000.0f;
constexpr uint32_t WIFI_INITIAL_RETRY_MS = 15000;
constexpr uint32_t WIFI_MAX_RETRY_MS = 60000;

struct OperationResult {
  bool ok;
  String message;
};

HX711 scale;
Preferences preferences;
WebServer server(80);
RawWindow<9> rawWindow;
Calibration calibration;
References references;

bool zeroConfigured = false;
bool configPresent = false;
bool sensorOk = false;
bool stable = false;
bool hasSmoothed = false;
bool hasLastRaw = false;
bool hasValidMeasurement = false;
bool serverStarted = false;
int32_t lastRaw = 0;
float smoothedRaw = 0.0f;
uint32_t lastSampleMs = 0;
uint32_t lastSensorProgressMs = 0;
uint32_t lastValidMeasurementMs = 0;
uint32_t lastWifiAttemptMs = 0;
uint32_t lastWifiConnectedMs = 0;
uint32_t wifiRetryMs = WIFI_INITIAL_RETRY_MS;
String serialLine;

const char* stateName(State state) {
  switch (state) {
    case State::SensorError:
      return "sensor_error";
    case State::Unstable:
      return "unstable";
    case State::Uncalibrated:
      return "uncalibrated";
    case State::NoBottle:
      return "no_bottle";
    case State::Valid:
      return "valid";
  }
  return "sensor_error";
}

State currentState() {
  return ScaleLogic::stateFor(sensorOk, stable, hasSmoothed, smoothedRaw,
                              calibration, references);
}

void appendFloat(String& json, float value, uint8_t digits = 1) {
  if (std::isfinite(value)) {
    json += String(static_cast<double>(value),
                   static_cast<unsigned int>(digits));
  } else {
    json += "null";
  }
}

String statusJson() {
  const State state = currentState();
  const bool calibrated = ScaleLogic::validCalibration(calibration);
  const bool referencesValid = ScaleLogic::validReferences(references);
  const bool wifiConnected = WiFi.status() == WL_CONNECTED;
  float grossG = NAN;
  const bool hasGross = hasSmoothed &&
                        ScaleLogic::grossGrams(calibration, smoothedRaw, grossG);
  const bool fillValid = state == State::Valid && hasGross;

  String json;
  json.reserve(900);
  json = "{\"config_version\":";
  json += configPresent ? String(CONFIG_VERSION) : String(0);
  json += ",\"state\":\"";
  json += stateName(state);
  json += "\",\"valid\":";
  json += fillValid ? "true" : "false";
  json += ",\"calibrated\":";
  json += calibrated ? "true" : "false";
  json += ",\"references_valid\":";
  json += referencesValid ? "true" : "false";
  json += ",\"sensor_ok\":";
  json += sensorOk ? "true" : "false";
  json += ",\"stable\":";
  json += stable ? "true" : "false";
  json += ",\"raw\":";
  if (hasLastRaw) {
    json += String(lastRaw);
  } else {
    json += "null";
  }
  json += ",\"zero_raw\":";
  if (zeroConfigured) {
    json += String(calibration.zeroRaw);
  } else {
    json += "null";
  }
  json += ",\"counts_per_g\":";
  appendFloat(json, calibrated ? calibration.countsPerG : NAN, 8);
  json += ",\"gross_g\":";
  appendFloat(json, hasGross ? grossG : NAN);
  json += ",\"remaining_g\":";
  appendFloat(json, fillValid ? ScaleLogic::remainingGrams(grossG, references)
                              : NAN);
  json += ",\"percent\":";
  if (fillValid) {
    json += String(ScaleLogic::fillPercent(grossG, references));
  } else {
    json += "null";
  }
  json += ",\"age_ms\":";
  if (hasValidMeasurement) {
    json += String(millis() - lastValidMeasurementMs);
  } else {
    json += "null";
  }
  json += ",\"estimated_references\":";
  if (referencesValid) {
    json += references.estimated ? "true" : "false";
  } else {
    json += "null";
  }
  json += ",\"empty_g\":";
  appendFloat(json, referencesValid ? references.emptyG : NAN);
  json += ",\"full_g\":";
  appendFloat(json, referencesValid ? references.fullG : NAN);
  json += ",\"wifi_configured\":";
  json += CO2_WIFI_CONFIGURED ? "true" : "false";
  json += ",\"wifi_connected\":";
  json += wifiConnected ? "true" : "false";
  json += ",\"rssi_dbm\":";
  if (wifiConnected) {
    json += String(WiFi.RSSI());
  } else {
    json += "null";
  }
  json += ",\"ip\":\"";
  if (wifiConnected) {
    json += WiFi.localIP().toString();
  }
  json += "\",\"uptime_ms\":";
  json += String(millis());
  json += ",\"publish_interval_ms\":";
  json += String(PUBLISH_INTERVAL_MS);
  json += "}";
  return json;
}

String percentJson() {
  const State state = currentState();
  float grossG = NAN;
  const bool fillValid = state == State::Valid && hasSmoothed &&
                         ScaleLogic::grossGrams(calibration, smoothedRaw, grossG);
  String json = "{\"percent\":";
  if (fillValid) {
    json += String(ScaleLogic::fillPercent(grossG, references));
  } else {
    json += "null";
  }
  json += ",\"valid\":";
  json += fillValid ? "true" : "false";
  json += ",\"state\":\"";
  json += stateName(state);
  json += "\"}";
  return json;
}

void loadConfig() {
  calibration = Calibration{};
  references = References{};
  zeroConfigured = false;
  configPresent = false;
  if (!preferences.begin("co2-scale", true)) {
    return;
  }
  configPresent = preferences.getUInt("version", 0) == CONFIG_VERSION;
  if (configPresent) {
    zeroConfigured = preferences.isKey("zero");
    calibration.zeroRaw = preferences.getLong("zero", 0);
    calibration.countsPerG = preferences.getFloat("counts", NAN);
    references.emptyG = preferences.getFloat("empty", NAN);
    references.fullG = preferences.getFloat("full", NAN);
    references.estimated = preferences.getBool("estimated", true);
  }
  preferences.end();
  if (!zeroConfigured) {
    calibration = Calibration{};
  }
  if (!ScaleLogic::validCalibration(calibration)) {
    calibration.countsPerG = 0.0f;
  }
  if (!ScaleLogic::validReferences(references)) {
    references = References{};
  }
}

bool saveConfig() {
  if (!preferences.begin("co2-scale", false)) {
    return false;
  }
  bool ok = true;
  if (preferences.getUInt("version", 0) != CONFIG_VERSION) {
    ok = preferences.putUInt("version", CONFIG_VERSION) > 0 && ok;
  }
  // Saving bottle references before the first tare must leave the zero key absent.
  if (zeroConfigured && (!preferences.isKey("zero") ||
                         preferences.getLong("zero", 0) != calibration.zeroRaw)) {
    ok = preferences.putLong("zero", calibration.zeroRaw) > 0 && ok;
  }
  if (!preferences.isKey("counts") ||
      preferences.getFloat("counts", NAN) != calibration.countsPerG) {
    ok = preferences.putFloat("counts", calibration.countsPerG) > 0 && ok;
  }
  if (!preferences.isKey("empty") ||
      preferences.getFloat("empty", NAN) != references.emptyG) {
    ok = preferences.putFloat("empty", references.emptyG) > 0 && ok;
  }
  if (!preferences.isKey("full") ||
      preferences.getFloat("full", NAN) != references.fullG) {
    ok = preferences.putFloat("full", references.fullG) > 0 && ok;
  }
  if (!preferences.isKey("estimated") ||
      preferences.getBool("estimated", true) != references.estimated) {
    ok = preferences.putBool("estimated", references.estimated) > 0 && ok;
  }
  preferences.end();
  configPresent = ok;
  return ok;
}

bool parseFloat(const char* text, float& value) {
  if (text == nullptr || *text == '\0') {
    return false;
  }
  char* end = nullptr;
  value = strtof(text, &end);
  return end != text && *end == '\0' && std::isfinite(value);
}

bool requireStableWindow() {
  return sensorOk && stable && rawWindow.full();
}

void resetFilter() {
  rawWindow.clear();
  stable = false;
  hasSmoothed = false;
}

OperationResult storageError() {
  return {false, "Could not save settings in non-volatile storage."};
}

OperationResult tareScale() {
  if (!requireStableWindow()) {
    return {false, "A stable measurement is required before taring."};
  }
  const int32_t previousZero = calibration.zeroRaw;
  const bool previousConfigured = zeroConfigured;
  calibration.zeroRaw = static_cast<int32_t>(std::lround(rawWindow.median()));
  zeroConfigured = true;
  if (!saveConfig()) {
    calibration.zeroRaw = previousZero;
    zeroConfigured = previousConfigured;
    return storageError();
  }
  resetFilter();
  return {true, "Empty platform tared. Zero point: " +
                    String(calibration.zeroRaw) + " raw counts."};
}

OperationResult calibrateScale(float referenceG) {
  if (!requireStableWindow()) {
    return {false, "A stable reference-mass measurement is required."};
  }
  if (!zeroConfigured) {
    return {false, "Tare the empty platform before calibration."};
  }
  float factor = 0.0f;
  if (!ScaleLogic::calibrationFactor(
          calibration.zeroRaw,
          static_cast<int32_t>(std::lround(rawWindow.median())), referenceG,
          rawWindow.span(), factor)) {
    return {false, "Invalid calibration mass or unstable sensor signal."};
  }
  const float previousFactor = calibration.countsPerG;
  calibration.countsPerG = factor;
  if (!saveConfig()) {
    calibration.countsPerG = previousFactor;
    return storageError();
  }
  resetFilter();
  return {true, "Calibration saved: " + String(factor, 8) + " counts/g."};
}

OperationResult confirmFullBottle() {
  if (!requireStableWindow()) {
    return {false, "A stable full-bottle measurement is required."};
  }
  float grossG = NAN;
  if (!ScaleLogic::grossGrams(calibration, smoothedRaw, grossG) ||
      grossG < ScaleLogic::kNoBottleThresholdG) {
    return {false, "A calibrated, stable full-bottle weight is required."};
  }
  const References previous = references;
  if (!ScaleLogic::estimatedReferences(grossG, NOMINAL_CO2_G, references)) {
    return {false, "The measured full-bottle weight is not plausible."};
  }
  if (!saveConfig()) {
    references = previous;
    return storageError();
  }
  return {true, "Full bottle confirmed. Full: " + String(references.fullG, 1) +
                    " g; estimated empty: " + String(references.emptyG, 1) +
                    " g."};
}

OperationResult setReferences(float emptyG, float fullG, bool estimated) {
  const References candidate{emptyG, fullG, estimated};
  if (!ScaleLogic::validReferences(candidate)) {
    return {false, "Invalid references. Require 0 <= empty < full <= 20000 g."};
  }
  const References previous = references;
  references = candidate;
  if (!saveConfig()) {
    references = previous;
    return storageError();
  }
  return {true, "Bottle references saved."};
}

void reportOperation(const OperationResult& result) {
  Serial.print(result.ok ? "OK " : "ERROR ");
  Serial.println(result.message);
}

void sendJson(int code, const String& json) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", json);
}

void sendOperation(const OperationResult& result) {
  String message = result.message;
  message.replace("\\", "\\\\");
  message.replace("\"", "\\\"");
  String json = "{\"ok\":";
  json += result.ok ? "true" : "false";
  json += ",\"message\":\"";
  json += message;
  json += "\"}";
  sendJson(result.ok ? 200 : 409, json);
}

void setupWebRoutes() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
  });
  server.on("/api/status", HTTP_GET, []() { sendJson(200, statusJson()); });
  server.on("/co2", HTTP_GET, []() { sendJson(200, statusJson()); });
  server.on("/ha/percent", HTTP_GET, []() { sendJson(200, percentJson()); });
  server.on("/api/tare", HTTP_POST, []() { sendOperation(tareScale()); });
  server.on("/api/calibrate", HTTP_POST, []() {
    float referenceG = NAN;
    if (!parseFloat(server.arg("grams").c_str(), referenceG)) {
      sendOperation({false, "Enter a valid reference mass in grams."});
      return;
    }
    sendOperation(calibrateScale(referenceG));
  });
  server.on("/api/references", HTTP_POST, []() {
    float emptyG = NAN;
    float fullG = NAN;
    if (!parseFloat(server.arg("empty_g").c_str(), emptyG) ||
        !parseFloat(server.arg("full_g").c_str(), fullG)) {
      sendOperation({false, "Enter valid empty and full weights in grams."});
      return;
    }
    sendOperation(setReferences(emptyG, fullG, server.arg("estimated") == "1"));
  });
  server.on("/api/bottle/full", HTTP_POST, []() {
    if (server.arg("confirm") != "yes") {
      sendOperation({false, "Explicit full-bottle confirmation is required."});
      return;
    }
    sendOperation(confirmFullBottle());
  });
  server.onNotFound([]() { server.send(404, "text/plain", "not found"); });
}

void printHelp() {
  Serial.println("status");
  Serial.println("tare                 save empty-platform zero point");
  Serial.println("cal GRAMS            calibrate with installed reference mass");
  Serial.println("full                 confirm new full bottle, nominal 2000 g");
  Serial.println("refs EMPTY FULL ESTIMATED  set references, ESTIMATED=0|1");
}

void processCommand(String line) {
  line.trim();
  if (line.isEmpty()) {
    return;
  }
  char buffer[160];
  if (line.length() >= sizeof(buffer)) {
    Serial.println("ERROR command_too_long");
    return;
  }
  line.toCharArray(buffer, sizeof(buffer));
  char* save = nullptr;
  char* command = strtok_r(buffer, " ", &save);
  if (strcasecmp(command, "status") == 0) {
    Serial.println(statusJson());
  } else if (strcasecmp(command, "tare") == 0) {
    reportOperation(tareScale());
  } else if (strcasecmp(command, "cal") == 0) {
    float referenceG = NAN;
    char* referenceText = strtok_r(nullptr, " ", &save);
    if (!parseFloat(referenceText, referenceG) ||
        strtok_r(nullptr, " ", &save) != nullptr) {
      Serial.println("ERROR usage_cal_grams");
      return;
    }
    reportOperation(calibrateScale(referenceG));
  } else if (strcasecmp(command, "full") == 0) {
    reportOperation(confirmFullBottle());
  } else if (strcasecmp(command, "refs") == 0) {
    float emptyG = NAN;
    float fullG = NAN;
    char* emptyText = strtok_r(nullptr, " ", &save);
    char* fullText = strtok_r(nullptr, " ", &save);
    char* estimatedText = strtok_r(nullptr, " ", &save);
    if (strtok_r(nullptr, " ", &save) != nullptr ||
        !parseFloat(emptyText, emptyG) || !parseFloat(fullText, fullG) ||
        estimatedText == nullptr ||
        (strcmp(estimatedText, "0") != 0 && strcmp(estimatedText, "1") != 0)) {
      Serial.println("ERROR usage_refs_empty_full_estimated");
      return;
    }
    reportOperation(setReferences(emptyG, fullG, strcmp(estimatedText, "1") == 0));
  } else if (strcasecmp(command, "help") == 0) {
    printHelp();
  } else {
    Serial.println("ERROR unknown_command");
  }
}

void readSerialCommands() {
  while (Serial.available() > 0) {
    const char incoming = static_cast<char>(Serial.read());
    if (incoming == '\r') {
      continue;
    }
    if (incoming == '\n') {
      processCommand(serialLine);
      serialLine = "";
    } else if (serialLine.length() < 159) {
      serialLine += incoming;
    }
  }
}

void sampleSensor() {
  const uint32_t now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSampleMs = now;
  if (!scale.is_ready()) {
    if (now - lastSensorProgressMs > SENSOR_TIMEOUT_MS) {
      sensorOk = false;
      resetFilter();
    }
    return;
  }

  const int32_t raw = scale.read();
  lastRaw = raw;
  hasLastRaw = true;
  if (!ScaleLogic::validRawSample(raw)) {
    sensorOk = false;
    resetFilter();
    return;
  }
  sensorOk = true;
  lastSensorProgressMs = now;
  rawWindow.add(raw);
  stable = rawWindow.full() && rawWindow.span() <= STABLE_MAX_SPAN;
  if (!stable) {
    return;
  }

  const float median = rawWindow.median();
  if (!hasSmoothed || std::fabs(median - smoothedRaw) > LARGE_STEP_RAW) {
    smoothedRaw = median;
  } else {
    smoothedRaw += SMOOTHING_ALPHA * (median - smoothedRaw);
  }
  hasSmoothed = true;
  lastValidMeasurementMs = now;
  hasValidMeasurement = true;
}

void startWifiAttempt(bool fullReset = false) {
#if CO2_WIFI_CONFIGURED
  if (fullReset) {
    WiFi.disconnect(false, false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  } else {
    WiFi.reconnect();
  }
  lastWifiAttemptMs = millis();
#endif
}

void setupNetwork() {
#if CO2_WIFI_CONFIGURED
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("co2-scale");
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttemptMs = millis();
#else
  WiFi.mode(WIFI_OFF);
#endif
}

void handleNetwork() {
#if CO2_WIFI_CONFIGURED
  const uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    lastWifiConnectedMs = now;
    wifiRetryMs = WIFI_INITIAL_RETRY_MS;
    if (!serverStarted) {
      server.begin();
      serverStarted = true;
      Serial.print("HTTP http://");
      Serial.print(WiFi.localIP());
      Serial.println("/");
    }
    server.handleClient();
    return;
  }
  if (serverStarted) {
    server.stop();
    serverStarted = false;
  }
  if (now - lastWifiAttemptMs >= wifiRetryMs) {
    const bool fullReset = now - lastWifiConnectedMs >= 120000;
    startWifiAttempt(fullReset);
    wifiRetryMs = min(wifiRetryMs * 2, WIFI_MAX_RETRY_MS);
  }
#endif
}

void setup() {
  Serial.begin(115200);
  delay(800);
  scale.begin(DT_PIN, SCK_PIN, 128);
  loadConfig();
  setupWebRoutes();
  setupNetwork();
  Serial.println("CO2_Scale ready; type help for commands");
}

void loop() {
  sampleSensor();
  readSerialCommands();
  handleNetwork();
}
