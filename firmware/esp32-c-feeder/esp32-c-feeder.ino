/*
  VanaBoat ESP32-C: automatic feeder unit
  DRAFT reference firmware, written 2026-12-14 as a temporary stand-in
  until the original unit firmware is recovered. Not field tested yet.
  Portion size and schedule below are placeholders to tune on the pond.

  Wiring (proposed):
    28BYJ-48 stepper via ULN2003: IN1 GPIO18, IN2 GPIO19,
                                  IN3 GPIO21, IN4 GPIO22
    Manual feed button (to GND) : GPIO32, internal pull-up
    Status LED                  : GPIO2
    Optional LoRa SX1278 (SPI)  : CS GPIO5, SCK GPIO18 is taken by the
    stepper, so remap stepper pins before enabling USE_LORA.
*/

#define USE_LORA 0
#if USE_LORA
#include <SPI.h>
#include <LoRa.h>
#define LORA_CS   5
#define LORA_RST  14
#define LORA_DIO0 26
#endif

const int STEPPER_PINS[4] = {18, 19, 21, 22};
const int PIN_BUTTON = 32;
const int PIN_LED = 2;

// Half-step sequence for 28BYJ-48 through ULN2003.
const uint8_t HALF_STEP[8][4] = {
  {1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},
  {0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}
};

// ---- Feeding placeholders, tune on the pond ----
const long STEPS_PER_PORTION = 2048;          // about half a drum turn
const unsigned long FEED_INTERVAL_MS = 6UL * 60UL * 60UL * 1000UL;  // 6 h
const unsigned long STEP_DELAY_MS = 2;

long stepsRemaining = 0;
int stepIndex = 0;
unsigned long lastStepMs = 0;
unsigned long lastFeedMs = 0;
bool buttonWasDown = false;

void startPortion(const char* source) {
  if (stepsRemaining > 0) return;  // never queue overlapping portions
  stepsRemaining = STEPS_PER_PORTION;
  lastFeedMs = millis();
  Serial.printf("{\"unit\":\"esp32-c-feeder\",\"event\":\"feed_start\",\"source\":\"%s\"}\n", source);
}

void releaseCoils() {
  for (int i = 0; i < 4; i++) digitalWrite(STEPPER_PINS[i], LOW);
}

void runStepper() {
  if (stepsRemaining <= 0) return;
  if (millis() - lastStepMs < STEP_DELAY_MS) return;
  lastStepMs = millis();
  stepIndex = (stepIndex + 1) % 8;
  for (int i = 0; i < 4; i++) digitalWrite(STEPPER_PINS[i], HALF_STEP[stepIndex][i]);
  stepsRemaining--;
  if (stepsRemaining == 0) {
    releaseCoils();  // no holding current, no heat, no battery drain
    Serial.println("{\"unit\":\"esp32-c-feeder\",\"event\":\"feed_done\"}");
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) pinMode(STEPPER_PINS[i], OUTPUT);
  releaseCoils();
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  lastFeedMs = millis();
#if USE_LORA
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("{\"unit\":\"esp32-c-feeder\",\"event\":\"lora_init_failed\"}");
  }
#endif
  Serial.println("{\"unit\":\"esp32-c-feeder\",\"status\":\"draft\"}");
}

void loop() {
  runStepper();

  bool buttonDown = (digitalRead(PIN_BUTTON) == LOW);
  if (buttonDown && !buttonWasDown) startPortion("button");
  buttonWasDown = buttonDown;

  if (millis() - lastFeedMs >= FEED_INTERVAL_MS) startPortion("schedule");

#if USE_LORA
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String msg;
    while (LoRa.available()) msg += (char)LoRa.read();
    if (msg == "FEED") startPortion("lora");
  }
#endif

  digitalWrite(PIN_LED, stepsRemaining > 0 ? HIGH : LOW);
}
