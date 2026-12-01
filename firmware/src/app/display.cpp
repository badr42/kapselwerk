#include "display.h"

#include <time.h>

#include "gc9b72.h"
#include "pins.h"

namespace display {
namespace {
Gc9b72 lcd;
int level = 200;
bool faceDrawn = false;
char lastTime[6] = "";
char lastDate[24] = "";
bool lastSynced = false;
bool nightMode = false;

const uint16_t kBlack = 0, kCream = Gc9b72::rgb(240, 225, 190), kGrey = Gc9b72::rgb(110, 110, 110),
               kRed = Gc9b72::rgb(230, 70, 40);

void textCentred(int y, const char* s, int scale, uint16_t c) {
  int w = (int)strlen(s) * 6 * scale - scale;
  lcd.text(180 - w / 2, y, s, scale, c);
}

void blankBand(int y, int h) { lcd.fillRect(0, y, Gc9b72::W, h, kBlack); }
}  // namespace

void begin() {
  // Backlight off until the first frame is drawn, then on.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pins::kScreenBl, 5000, 8, 0);
  ledcWrite(pins::kScreenBl, 0);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(pins::kScreenBl, 0);
  ledcWrite(0, 0);
#endif
  lcd.begin(pins::kScreenSck, pins::kScreenMosi, pins::kScreenCs, pins::kScreenDc, pins::kScreenRst,
            80000000);  // clean at 80 MHz on the bench
  lcd.setRotation(1);
  lcd.fill(kBlack);
  brightness(level);
}

void brightness(int v) {
  level = constrain(v, 8, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pins::kScreenBl, level);
#else
  ledcWrite(0, level);
#endif
}
int brightness() { return level; }

void message(const char* title, const char* l1, const char* l2, const char* l3) {
  faceDrawn = false;
  lcd.fill(kBlack);
  textCentred(110, title, 3, kCream);
  textCentred(165, l1, 2, kCream);
  textCentred(195, l2, 2, kGrey);
  textCentred(225, l3, 2, kGrey);
}

void progress(int pct) {
  pct = constrain(pct, 0, 100);
  lcd.fillRect(80, 265, 200, 14, kGrey);
  lcd.fillRect(82, 267, 196 * pct / 100, 10, kRed);
}

void setNight(bool on) {
  if (on != nightMode) {
    nightMode = on;
    faceDrawn = false;  // redraw in the new colours
  }
}
bool night() { return nightMode; }

void invalidate() {
  faceDrawn = false;
}

void clock(const struct tm& t, bool synced) {
  // Night: everything red, nothing blue or white to wake dark-adapted eyes.
  const uint16_t cTime = nightMode ? Gc9b72::rgb(170, 0, 0) : kCream;
  const uint16_t cDate = nightMode ? Gc9b72::rgb(90, 0, 0) : kRed;
  const uint16_t cRing = nightMode ? Gc9b72::rgb(45, 0, 0) : kGrey;
  const uint16_t cIdle = nightMode ? Gc9b72::rgb(70, 0, 0) : kGrey;
  if (!faceDrawn) {
    lcd.fill(kBlack);
    lcd.fillCircle(180, 180, 179, cRing);  // thin ring on the edge of the glass
    lcd.fillCircle(180, 180, 176, kBlack);
    lastTime[0] = lastDate[0] = 0;
    faceDrawn = true;
  }
  char hm[6];
  snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
  if (strcmp(hm, lastTime) != 0 || synced != lastSynced) {
    blankBand(120, 80);
    // 5 chars x 6 px x scale 10 = 300 px wide, 70 px tall
    textCentred(125, synced ? hm : "--:--", 10, cTime);
    strcpy(lastTime, hm);
  }
  static const char* kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  static const char* kMonths[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                  "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  char date[24];
  if (synced) snprintf(date, sizeof(date), "%s %d %s", kDays[t.tm_wday], t.tm_mday, kMonths[t.tm_mon]);
  else snprintf(date, sizeof(date), "SETTING THE TIME");
  if (strcmp(date, lastDate) != 0 || synced != lastSynced) {
    blankBand(225, 30);
    textCentred(228, date, 3, synced ? cDate : cIdle);
    strcpy(lastDate, date);
  }
  lastSynced = synced;
}
}  // namespace display
