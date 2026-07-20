/*
 * ESP32 Capacitive Soil Moisture -> MQTT
 * --------------------------------------
 * Reads a capacitive soil-moisture probe on an ADC pin, converts the
 * raw reading into a 0-100% moisture value using calibrated dry/wet
 * endpoints, and publishes it to MQTT as a JSON payload every 30s.
 *
 * This is the core of a smart-irrigation node: a calibrated analog
 * read plus clean JSON telemetry a downstream controller can act on.
 *
 * Required libraries (install via Library Manager):
 *   - "PubSubClient" by Nick O'Leary
 *   - "ArduinoJson" by Benoit Blanchon
 *
 * Wiring (capacitive soil sensor, analog output):
 *   Sensor VCC  -> ESP32 3V3
 *   Sensor GND  -> ESP32 GND
 *   Sensor AOUT -> ESP32 GPIO34  (ADC1 channel, input-only, safe with WiFi)
 *
 *   Note: use an ADC1 pin (GPIO32-39). ADC2 pins do not work while WiFi
 *   is active on the ESP32.
 *
 * Calibration (do this once for YOUR probe):
 *   1. Flash first, open Serial Monitor at 115200, watch the raw value.
 *   2. Hold the probe in air / bone-dry soil  -> note the raw reading (DRY).
 *   3. Dip it in a glass of water to the line  -> note the raw reading (WET).
 *   4. Put those two numbers in config.h (SOIL_RAW_DRY / SOIL_RAW_WET).
 *      For most capacitive probes DRY (~3200) is HIGHER than WET (~1400).
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Fill in WiFi + MQTT broker + your calibration values.
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * Sample MQTT payload:
 *   {"moisture_pct":42.5,"raw":2380,"uptime_s":120}
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

const uint32_t PUBLISH_INTERVAL_MS = 30 * 1000UL;
const uint8_t  SOIL_PIN            = 34;   // ADC1, input-only
const uint8_t  SAMPLE_COUNT        = 16;   // averaged reads to reduce noise

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

// Average several ADC reads for a steadier value.
int readSoilRaw() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < SAMPLE_COUNT; i++) {
    sum += analogRead(SOIL_PIN);
    delay(5);
  }
  return (int)(sum / SAMPLE_COUNT);
}

// Map raw ADC to 0-100%. DRY endpoint -> 0%, WET endpoint -> 100%.
// Works whether DRY is higher or lower than WET.
float rawToPercent(int raw) {
  float pct = (float)(raw - SOIL_RAW_DRY) * 100.0f /
              (float)(SOIL_RAW_WET - SOIL_RAW_DRY);
  if (pct < 0.0f)   pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  return pct;
}

void connectWiFi() {
  Serial.print(F("[wifi] connecting to "));
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("[wifi] IP: "));
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  while (!mqtt.connected()) {
    Serial.print(F("[mqtt] connecting... "));
    bool ok = strlen(MQTT_USER) > 0
      ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)
      : mqtt.connect(MQTT_CLIENT_ID);
    if (ok) {
      Serial.println(F("ok"));
    } else {
      Serial.print(F("failed state="));
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  analogReadResolution(12);           // 0-4095
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);  // full ~0-3.3V range

  connectWiFi();
}

void loop() {
  static uint32_t lastPublish = 0;

  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  uint32_t now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS || lastPublish == 0) {
    int   raw = readSoilRaw();
    float pct = rawToPercent(raw);

    StaticJsonDocument<128> doc;
    doc["moisture_pct"] = pct;
    doc["raw"]          = raw;
    doc["uptime_s"]     = now / 1000UL;

    char buf[128];
    size_t n = serializeJson(doc, buf, sizeof(buf));
    Serial.print(F("[mqtt] "));
    Serial.println(buf);
    mqtt.publish(MQTT_TOPIC, buf, n);

    lastPublish = now;
  }

  delay(50);
}
