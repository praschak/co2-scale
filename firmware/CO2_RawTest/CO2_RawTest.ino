// Board XIAO_ESP32C6. Library "HX711 Arduino Library" by Bogdan Necula.
// USB serial, 115200 baud. No automatic tare or saved settings.
#include <Arduino.h>
#include <HX711.h>

HX711 scale;
constexpr uint8_t DT_PIN = 22;   // D4, blue
constexpr uint8_t SCK_PIN = 23;  // D5, green

void setup() {
  Serial.begin(115200);
  delay(800);
  scale.begin(DT_PIN, SCK_PIN, 128);
}

void loop() {
  if (!scale.wait_ready_timeout(1500, 1)) {
    Serial.println("HX711 not responding. Check 3V3, GND, DT and SCK.");
    return;
  }
  const long raw = scale.read();
  Serial.print("Rohwert: ");
  Serial.print(raw);
  if (raw == 8388607L || raw == -8388608L) {
    Serial.print("  Measurement limit: check E+/E- and A+/A-.");
  }
  Serial.println();
  delay(250);
}
