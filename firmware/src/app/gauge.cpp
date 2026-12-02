#include "gauge.h"

#include "data.h"
#include "pins.h"

namespace gauge {
namespace {
float shown = -1;            // value 0..100 the needle shows; -1 = never set
uint32_t releaseAt = 0;      // when to stop driving the servo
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
}  // namespace

void begin() {
  pinMode(pins::kServo, INPUT);  // undriven: the servo stays where it is
}

void loop(bool night) {
  if (releaseAt && (int32_t)(millis() - releaseAt) >= 0) {
    releaseAt = 0;
    servoRelease();
  }
  if (night) return;  // quiet hours: the needle stays put
  data::Weather w = data::weather();
  if (!w.ok) return;
  float v = constrain((w.temp - kTempMin) * 100 / (kTempMax - kTempMin), 0.0f, 100.0f);
  if (shown < 0 || fabsf(v - shown) >= 1) moveTo(v);
}
}  // namespace gauge
