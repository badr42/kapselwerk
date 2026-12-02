#include "display.h"

#include <Preferences.h>

#include "fonts_inter.h"
#include "gc9b72.h"
#include "pins.h"

namespace display {
namespace {
Gc9b72 lcd;
Canvas cv;
int level = 200;
bool nightMode = false;
int levelDay = 200, levelNight = 12;

// Pultwerk01's palette (desk_display.py), and a red one for the night that
// keeps everything dim and free of blue.
const Theme kDay = {0, Canvas::rgb(255, 255, 255), Canvas::rgb(120, 120, 126), Canvas::rgb(52, 52, 58),
                    Canvas::rgb(232, 89, 12)};
const Theme kNight = {0, Canvas::rgb(170, 0, 0), Canvas::rgb(95, 0, 0), Canvas::rgb(40, 0, 0),
                      Canvas::rgb(120, 0, 0)};
}  // namespace

void begin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pins::kScreenBl, 5000, 8, 0);
  ledcWrite(pins::kScreenBl, 0);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(pins::kScreenBl, 0);
  ledcWrite(0, 0);
#endif
  Preferences p;
  p.begin("display", true);
  levelDay = p.getInt("day", levelDay);
  levelNight = p.getInt("night", levelNight);
  p.end();
  lcd.begin(pins::kScreenSck, pins::kScreenMosi, pins::kScreenCs, pins::kScreenDc, pins::kScreenRst,
            80000000);  // clean at 80 MHz on the bench
  lcd.setRotation(1);
  if (!cv.begin()) Serial.println("No PSRAM for the frame buffer");
  cv.fill(0);
  push();
  brightness(levelDay);
}

int dayLevel() { return levelDay; }
int nightLevel() { return levelNight; }
void setLevels(int day, int night) {
  levelDay = constrain(day, 8, 255);
  levelNight = constrain(night, 1, 255);
  Preferences p;
  p.begin("display", false);
  p.putInt("day", levelDay);
  p.putInt("night", levelNight);
  p.end();
  applyLevel();
}
void applyLevel() { brightness(nightMode ? levelNight : levelDay); }

void brightness(int v) {
  level = constrain(v, 0, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pins::kScreenBl, level);
#else
  ledcWrite(0, level);
#endif
}
int brightness() { return level; }

Canvas& canvas() { return cv; }
void push() {
  if (cv.pixels()) lcd.pushNative(cv.pixels());
}
const Theme& theme() { return nightMode ? kNight : kDay; }
void setNight(bool on) { nightMode = on; }
bool night() { return nightMode; }

void message(const char* title, const char* l1, const char* l2, const char* l3) {
  const Theme& t = kDay;  // setup and updates always readable
  cv.fill(t.bg);
  cv.text(180, 120, title, kLight15, t.fg, Canvas::Centre, 5);
  cv.text(180, 168, l1, kLight15, t.fg);
  cv.text(180, 196, l2, kLight13, t.dim);
  cv.text(180, 222, l3, kLight13, t.dim);
  push();
}

void progress(int pct) {
  pct = constrain(pct, 0, 100);
  cv.arc(180, 180, 167, 0, 360, 1, kDay.faint);
  cv.arc(180, 180, 167, -90, -90 + 3.6f * pct, 2, kDay.accent);
  push();
}
}  // namespace display
