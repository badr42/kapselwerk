#include "light.h"

#include <Wire.h>

#include "pins.h"

namespace light {
namespace {
bool ok = false;
bool isNight = false;
float smooth = -1;
uint32_t lastRead = 0, condSince = 0;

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
  ok = command(0x01) && command(0x10);
  Serial.printf("Light sensor %s\n", ok ? "found at 0x23" : "not found: night mode off");
  return ok;
}

void loop() {
  if (!ok || millis() - lastRead < 500) return;
  lastRead = millis();
  if (Wire.requestFrom((int)pins::kBh1750Addr, 2) != 2) return;
  float v = ((Wire.read() << 8) | Wire.read()) / 1.2f;
  smooth = smooth < 0 ? v : smooth * 0.7f + v * 0.3f;

  // The condition that would flip the mode; it has to hold kHoldMs.
  bool wantFlip = isNight ? smooth > kNightOffLux : smooth < kNightOnLux;
  if (!wantFlip) {
    condSince = 0;
  } else if (!condSince) {
    condSince = millis();
  } else if (millis() - condSince >= kHoldMs) {
    isNight = !isNight;
    condSince = 0;
    Serial.printf("Night mode %s (%.1f lux)\n", isNight ? "on" : "off", smooth);
  }
}

bool present() { return ok; }
float lux() { return ok ? smooth : -1; }
bool night() { return isNight; }
}  // namespace light
