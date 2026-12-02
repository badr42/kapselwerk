#include "gauge.h"

#include <Wire.h>

#include "data.h"
#include "oled.h"
#include "pins.h"

namespace gauge {
namespace {
Oled oled;
bool oledOk = false, oledOn = false;
char oledText[16] = "";
float shown = -1;            // value 0..100 the needle shows; -1 = never set
uint32_t releaseAt = 0;      // when to stop driving the servo
uint32_t lastOledTry = 0;
constexpr int kServoCh = 2;  // LEDC channel 2 = timer 1 (backlight is 0)

void servoWrite(int us) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pins::kServo, (uint32_t)us * 16384 / 20000);
#else
  ledcWrite(kServoCh, (uint32_t)us * 16384 / 20000);
#endif
}

void servoAttach() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pins::kServo, 50, 14, kServoCh);
#else
  ledcSetup(kServoCh, 50, 14);
  ledcAttachPin(pins::kServo, kServoCh);
#endif
}

void servoRelease() {
  servoWrite(0);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(pins::kServo);
#else
  ledcDetachPin(pins::kServo);
#endif
  pinMode(pins::kServo, INPUT);
}

void moveTo(float v) {
  servoAttach();
  servoWrite(kUs0 + (int)((kUs100 - kUs0) * v / 100));
  shown = v;
  releaseAt = millis() + 800;  // time to travel, then let go (Pultwerk01's settle_seconds 0.6)
}

void oledShow(const char* s) {
  if (!oledOk || (oledOn && strcmp(s, oledText) == 0)) return;
  strncpy(oledText, s, sizeof(oledText) - 1);
  if (!oledOn) oled.power(true);
  oledOn = true;
  oled.clear();
  // 2x font, centred in the lit area (the case window crops to 22.4 x 5.6 mm)
  int w = strlen(s) * 12;
  oled.text((Oled::W - w) / 2, 9, s, 2);
  oled.show();
}

void probeOled() {
  Wire.beginTransmission(pins::kOledAddr);  // Wire is started by light::begin()
  oledOk = Wire.endTransmission() == 0 && oled.begin(pins::kOledAddr);
  oledOn = oledOk;
  oledText[0] = 0;
}

void oledOff() {
  if (oledOk && oledOn) oled.power(false);
  oledOn = false;
}
}  // namespace

void begin() {
  pinMode(pins::kServo, INPUT);  // undriven: the servo stays where it is
  probeOled();
  Serial.printf("OLED %s\n", oledOk ? "found" : "not found");
}

void loop(bool night) {
  if (releaseAt && (int32_t)(millis() - releaseAt) >= 0) {
    releaseAt = 0;
    servoRelease();
  }
  // A new OLED may be plugged in later: look again every 30 s.
  if (!oledOk && millis() - lastOledTry > 30000) {
    lastOledTry = millis();
    probeOled();
    if (oledOk) Serial.println("OLED found");
  }

  data::Weather w = data::weather();
  if (night) {
    oledOff();  // quiet hours: dark OLED, needle frozen
    return;
  }
  if (!w.ok) {
    oledShow("OUT --");
    return;
  }
  char b[16];
  snprintf(b, sizeof(b), "OUT %dC", (int)lroundf(w.temp));
  oledShow(b);
  float v = constrain((w.temp - kTempMin) * 100 / (kTempMax - kTempMin), 0.0f, 100.0f);
  if (shown < 0 || fabsf(v - shown) >= 1) moveTo(v);
}
}  // namespace gauge
