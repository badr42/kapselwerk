// Kapselwerk standalone bench experiment v1. Not production firmware.
// Arduino-ESP32; Adafruit SSD1306 + Adafruit GFX via Library Manager.
// Connect controller USB only. OLED and encoder VCC -> 3V3, never 5V.
#include <Arduino.h>
#include <initializer_list>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "bench_model_v1.h"

using namespace kapselwerk_bench;
constexpr uint8_t PIN_CLK = 39, PIN_DT = 40, PIN_SW = 5, PIN_BACK = 6;
constexpr uint8_t PIN_SDA = 1, PIN_SCL = 2;
constexpr uint8_t EDGES_PER_DETENT = 4; // Try 2 if one event needs two notches.
constexpr int ENCODER_DIRECTION = 1;    // Set -1 if clockwise decreases.
constexpr uint32_t OLED_CLOCK = 400000;

Adafruit_SSD1306 oled(128, 32, &Wire, -1, OLED_CLOCK, OLED_CLOCK);
Model model;
Button knobButton, backButton;
Quadrature decoder(EDGES_PER_DETENT);
portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
volatile int32_t pendingSteps = 0;
bool oledReady = false, displaySleeping = false;
uint32_t lastDraw = 0, lastReport = 0;

uint8_t ARDUINO_ISR_ATTR encoderState() {
  return (digitalRead(PIN_CLK) ? 2 : 0) | (digitalRead(PIN_DT) ? 1 : 0);
}
void ARDUINO_ISR_ATTR encoderInterrupt() {
  portENTER_CRITICAL_ISR(&encoderMux);
  pendingSteps += decoder.update(encoderState());
  portEXIT_CRITICAL_ISR(&encoderMux);
}
int takeSteps() {
  portENTER_CRITICAL(&encoderMux);
  int32_t value = pendingSteps;
  pendingSteps = 0;
  portEXIT_CRITICAL(&encoderMux);
  return int(value) * ENCODER_DIRECTION;
}
const char* stateName() {
  switch (model.timer) {
    case TimerState::Ready: return "SET";
    case TimerState::Running: return "RUNNING";
    case TimerState::Paused: return "PAUSED";
    case TimerState::Done: return "DONE";
  }
  return "?";
}
void timeText(char* out, size_t capacity, uint32_t ms) {
  uint32_t seconds = (ms + 999) / 1000;
  snprintf(out, capacity, "%02lu:%02lu", (unsigned long)(seconds / 60),
           (unsigned long)(seconds % 60));
}
void line(int x, int y, const char* text, int size = 1) {
  oled.setTextSize(size); oled.setCursor(x, y); oled.print(text);
}
void draw(uint32_t now) {
  if (!oledReady) return;
  if (displaySleeping != model.sleeping) {
    displaySleeping = model.sleeping;
    oled.ssd1306_command(displaySleeping ? SSD1306_DISPLAYOFF : SSD1306_DISPLAYON);
  }
  if (model.sleeping) return;
  oled.clearDisplay();
  char text[32], remaining[8];
  timeText(remaining, sizeof remaining, model.remaining(now));
  if (model.page == Page::Home) {
    if (model.timer == TimerState::Ready) line(0, 0, "KAPSELWERK BENCH");
    else { snprintf(text, sizeof text, "%s %s", stateName(), remaining); line(0, 0, text); }
    line(0, 10, model.choice == 0 ? "TIMER" : "INPUTS", 2);
    line(0, 25, "TURN choose CLICK go");
  } else if (model.page == Page::Timer) {
    snprintf(text, sizeof text, "TIMER %s", stateName()); line(0, 0, text);
    line(0, 9, remaining, 2);
    snprintf(text, sizeof text, "%u%%", unsigned(model.progress(now))); line(88, 10, text);
    oled.drawRect(86, 20, 42, 4, SSD1306_WHITE);
    oled.fillRect(87, 21, model.progress(now) * 40 / 100, 2, SSD1306_WHITE);
    const char* hint = model.timer == TimerState::Ready ? "TURN +/-15s CLICK run" :
                       model.timer == TimerState::Running ? "CLICK pause BACK home" :
                       model.timer == TimerState::Paused ? "CLICK resume BK home" :
                       "CLICK reset BK home";
    line(0, 25, hint);
  } else {
    line(0, 0, "INPUT DIAGNOSTICS");
    snprintf(text, sizeof text, "POS %ld", (long)model.position); line(0, 11, text);
    snprintf(text, sizeof text, "SW:%u BACK:%u", unsigned(digitalRead(PIN_SW) == LOW),
             unsigned(digitalRead(PIN_BACK) == LOW)); line(0, 22, text);
  }
  oled.display();
}
void report(uint32_t now) {
  Serial.printf("page=%u timer=%s remaining_ms=%lu progress=%u pos=%ld sleep=%u\n",
                unsigned(model.page), stateName(), (unsigned long)model.remaining(now),
                unsigned(model.progress(now)), (long)model.position, unsigned(model.sleeping));
}
void setup() {
  Serial.begin(115200);
  pinMode(PIN_CLK, INPUT_PULLUP); pinMode(PIN_DT, INPUT_PULLUP);
  pinMode(PIN_SW, INPUT_PULLUP); pinMode(PIN_BACK, INPUT_PULLUP);
  uint32_t now = millis();
  knobButton.begin(digitalRead(PIN_SW) == LOW, now);
  backButton.begin(digitalRead(PIN_BACK) == LOW, now);
  decoder.begin(encoderState());
  attachInterrupt(PIN_CLK, encoderInterrupt, CHANGE);
  attachInterrupt(PIN_DT, encoderInterrupt, CHANGE);
  Wire.begin(PIN_SDA, PIN_SCL, OLED_CLOCK);
  Wire.setTimeOut(25);
  uint8_t address = 0;
  for (uint8_t candidate : {uint8_t(0x3C), uint8_t(0x3D)}) {
    Wire.beginTransmission(candidate);
    if (Wire.endTransmission() == 0) { address = candidate; break; }
  }
  // Preserve explicit SDA/SCL: do not let begin() start the bus again.
  oledReady = address && oled.begin(SSD1306_SWITCHCAPVCC, address, false, false);
  if (oledReady) {
    oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextWrap(false);
    draw(now);
  }
  Serial.println("Kapselwerk bench v1: encoder, Back, OLED; no servo or network.");
  Serial.printf("Flash=%lu PSRAM=%lu OLED=0x%02x ready=%u edges/detent=%u\n",
                (unsigned long)ESP.getFlashChipSize(), (unsigned long)ESP.getPsramSize(),
                address, unsigned(oledReady), EDGES_PER_DETENT);
  if (!oledReady) Serial.println("OLED absent/init failed; controls still report over Serial.");
}
void loop() {
  uint32_t now = millis();
  bool interaction = false;
  model.tick(now);
  bool knobDown = digitalRead(PIN_SW) == LOW;
  bool backDown = digitalRead(PIN_BACK) == LOW;
  ButtonEvent back = backButton.update(backDown, now, 1500);
  ButtonEvent click = knobButton.update(knobDown, now);
  int steps = takeSteps();
  // Apply turns while asleep before a wake event, so the waking gesture
  // cannot also change the selection/value. Suppress accidental chords.
  if (steps && !backDown && !knobDown) { model.turn(steps, now); interaction = true; }
  if (back == ButtonEvent::Hold) { model.holdBack(now); interaction = true; }
  else if (back == ButtonEvent::Click) { model.back(now); interaction = true; }
  else if (click == ButtonEvent::Click && !backDown) { model.click(now); interaction = true; }
  if (uint32_t(now - lastReport) >= 1000 || interaction) {
    report(now); lastReport = now;
  }
  if (uint32_t(now - lastDraw) >= 50) {
    draw(now); lastDraw = now;
  }
  delay(1);
}
