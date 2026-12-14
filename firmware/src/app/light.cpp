#include "light.h"

#include <Preferences.h>
#include <Wire.h>

#include "pins.h"

namespace light {
namespace {
bool ok = false, wasOk = false;
bool isNight = false;     // the sensor's own decision
int manualMode = -1;      // -1 none, 0 forced day, 1 forced night
uint32_t lastGood = 0;
float smooth = -1;
uint32_t lastRead = 0, condSince = 0;
float onBelow = 1.5f, offAbove = 4.0f;  // defaults: night once the lights are off

bool command(uint8_t c) {
  Wire.beginTransmission(pins::kBh1750Addr);
  Wire.write(c);
  return Wire.endTransmission() == 0;
}
}  // namespace

bool begin() {
  Wire.begin(pins::kI2cSda, pins::kI2cScl, 400000);
  Wire.setTimeOut(20);
  // power on, then continuous high-resolution mode (1 lx, 120 ms per reading)
  Preferences p;
  p.begin("light", true);
  onBelow = p.getFloat("night", onBelow);
  offAbove = p.getFloat("day", offAbove);
  p.end();
  ok = wasOk = command(0x01) && command(0x10);
  lastGood = millis();
  Serial.printf("Light sensor %s\n", ok ? "found at 0x23" : "not found: night mode off");
  return ok;
}

void loop() {
  if (!wasOk || millis() - lastRead < 500) return;
  lastRead = millis();
  if (Wire.requestFrom((int)pins::kBh1750Addr, 2) != 2) {
    // Lost the sensor (the SDA link into GPIO 1 came loose twice on the bench):
    // after 10 s go back to day, so a stale dark reading can't keep it red.
    if (ok && millis() - lastGood > 10000) {
      ok = false;
      isNight = false;
      smooth = -1;
      Serial.println("Light sensor stopped answering: night mode off");
    }
    return;
  }
  if (!ok) {
    command(0x01);
    command(0x10);  // it may have lost power: set the mode again
    Serial.println("Light sensor back");
  }
  ok = true;
  lastGood = millis();
  float v = ((Wire.read() << 8) | Wire.read()) / 1.2f;
  smooth = smooth < 0 ? v : smooth * 0.7f + v * 0.3f;

  // The condition that would flip the mode; it has to hold kHoldMs.
  bool wantFlip = isNight ? smooth > offAbove : smooth < onBelow;
  if (!wantFlip) {
    condSince = 0;
  } else if (!condSince) {
    condSince = millis();
  } else if (millis() - condSince >= kHoldMs) {
    isNight = !isNight;
    condSince = 0;
    Serial.printf("Night mode %s (%.1f lux)\n", isNight ? "on" : "off", smooth);
  }
  // the room has come round to the manual choice: hand back to the sensor
  if (manualMode >= 0 && (manualMode == 1) == isNight) {
    manualMode = -1;
    Serial.println("Manual night/day ended: the room agrees");
  }
}

bool present() { return ok; }
bool lost() { return wasOk && !ok; }
float lux() { return ok ? smooth : -1; }
bool night() { return manualMode >= 0 ? manualMode == 1 : isNight; }
bool manual() { return manualMode >= 0; }
void toggleManual() {
  bool want = !night();
  manualMode = (want == isNight) ? -1 : (want ? 1 : 0);
  Serial.printf("Manual: %s\n", want ? "night" : "day");
}
void morning() {
  if (!night()) return;
  manualMode = isNight ? 0 : -1;
  Serial.println("Morning: day");
}
float nightOn() { return onBelow; }
float dayOn() { return offAbove; }

bool setLevels(float nightBelow, float dayAbove) {
  if (!(nightBelow >= 0 && nightBelow < dayAbove && dayAbove <= 1000)) return false;
  onBelow = nightBelow;
  offAbove = dayAbove;
  condSince = 0;
  Preferences p;
  p.begin("light", false);
  p.putFloat("night", onBelow);
  p.putFloat("day", offAbove);
  p.end();
  Serial.printf("Night below %.1f lux, day above %.1f lux\n", onBelow, offAbove);
  return true;
}
}  // namespace light
