/*
  VanaBoat ESP32-B: water quality sensing unit
  DRAFT reference firmware, written 2026-12-14 as a temporary stand-in
  until the original unit firmware is recovered. Not field tested yet.
  Calibration constants below are placeholders and MUST be replaced with
  values from buffer solutions and a reference TDS meter before any
  reading is trusted.

  Wiring (proposed):
    pH probe module analog out   -> GPIO34 (ADC1, input only)
    TDS probe module analog out  -> GPIO35 (ADC1, input only)
    DS18B20 data (4.7k pull-up)  -> GPIO27
  ADC1 pins are used so readings stay valid while WiFi is active.
*/

#include <OneWire.h>
#include <DallasTemperature.h>

#define PIN_PH_ADC   34
#define PIN_TDS_ADC  35
#define PIN_DS18B20  27

OneWire oneWire(PIN_DS18B20);
DallasTemperature tempSensor(&oneWire);

// ---- Calibration placeholders, replace after bench calibration ----
// pH: voltage measured in pH 7.00 and pH 4.00 buffer solutions.
const float PH_VOLTAGE_AT_7 = 1.65f;
const float PH_VOLTAGE_AT_4 = 2.05f;
// TDS: scale factor against a reference meter at 25 C.
const float TDS_CAL_FACTOR  = 1.00f;

const unsigned long SAMPLE_INTERVAL_MS = 5000;
unsigned long lastSampleMs = 0;

float readMedianVoltage(int pin) {
  const int N = 15;
  int samples[N];
  for (int i = 0; i < N; i++) {
    samples[i] = analogRead(pin);
    delay(4);
  }
  // simple insertion sort, N is tiny
  for (int i = 1; i < N; i++) {
    int key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }
  return samples[N / 2] * 3.3f / 4095.0f;
}

float voltageToPh(float v) {
  float slope = (7.0f - 4.0f) / (PH_VOLTAGE_AT_7 - PH_VOLTAGE_AT_4);
  return 7.0f + slope * (v - PH_VOLTAGE_AT_7);
}

float voltageToTdsPpm(float v, float tempC) {
  // Standard cubic approximation for common analog TDS modules,
  // temperature compensated to 25 C.
  float compCoeff = 1.0f + 0.02f * (tempC - 25.0f);
  float vc = v / compCoeff;
  float ppm = (133.42f * vc * vc * vc - 255.86f * vc * vc + 857.39f * vc) * 0.5f;
  return ppm * TDS_CAL_FACTOR;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_PH_ADC, ADC_11db);
  analogSetPinAttenuation(PIN_TDS_ADC, ADC_11db);
  tempSensor.begin();
  Serial.println("{\"unit\":\"esp32-b-sensing\",\"status\":\"draft\",\"calibrated\":false}");
}

void loop() {
  if (millis() - lastSampleMs < SAMPLE_INTERVAL_MS) return;
  lastSampleMs = millis();

  tempSensor.requestTemperatures();
  float tempC = tempSensor.getTempCByIndex(0);
  bool tempOk = (tempC > -50.0f && tempC < 85.0f);
  if (!tempOk) tempC = 25.0f;  // compensation fallback, flagged in output

  float phV  = readMedianVoltage(PIN_PH_ADC);
  float tdsV = readMedianVoltage(PIN_TDS_ADC);
  float ph   = voltageToPh(phV);
  float tds  = voltageToTdsPpm(tdsV, tempC);

  // One JSON line per sample so the drive unit, a logger, or a LoRa
  // bridge can consume it without parsing free text.
  Serial.printf(
    "{\"unit\":\"esp32-b-sensing\",\"ph\":%.2f,\"tds_ppm\":%.0f,"
    "\"temp_c\":%.1f,\"temp_ok\":%s,\"calibrated\":false}\n",
    ph, tds, tempC, tempOk ? "true" : "false");
}
