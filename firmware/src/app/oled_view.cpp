#include "oled_view.h"

#include <Preferences.h>
#include <Wire.h>
#include <time.h>

#include "alarm.h"
#include "data.h"
#include "gauge.h"
#include "oled.h"
#include "pins.h"
#include "settings.h"

namespace oled_view {
namespace {
Oled oled;
bool ok = false, on = false;
uint8_t mask = 1 << Outdoor;  // until the page says otherwise
uint32_t lastProbe = 0, shownSince = 0;
int cur = 0;
String lastFrame, nowShowing;
int shiftX = 0, shiftY = 0;
uint32_t lastShift = 0;

const char* kIds[kItems] = {"outdoor", "time", "date", "hijri", "prayer", "alarm", "ticker", "gauge"};
const char* kNames[kItems] = {"Outdoor temperature", "Time", "Date", "Hijri date", "Next prayer", "Next alarm",
                              "First ticker", "Gauge reading"};
const char* kMonthsShort[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char* kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

void probe() {
  Wire.beginTransmission(pins::kOledAddr);  // Wire is started by light::begin()
  ok = Wire.endTransmission() == 0 && oled.begin(pins::kOledAddr);
  on = ok;
  lastFrame = "";
}

// label (small) and value (large) for one item; false if it has nothing to show
bool content(Item it, String& label, String& value) {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  bool synced = t.tm_year + 1900 >= 2025;
  char b[32];
  switch (it) {
    case Outdoor: {
      data::Weather w = data::weather();
      label = "OUTSIDE";
      if (!w.ok) value = "--";
      else {
        snprintf(b, sizeof(b), "%d\x7F" "C", (int)lroundf(w.temp));
        value = b;
      }
      return true;
    }
    case Time:
      if (!synced) return false;
      label = kDays[t.tm_wday];
      snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
      value = b;
      return true;
    case Date:
      if (!synced) return false;
      label = kDays[t.tm_wday];
      snprintf(b, sizeof(b), "%d %s", t.tm_mday, kMonthsShort[t.tm_mon]);
      value = b;
      return true;
    case Hijri: {
      data::Prayer p = data::prayer();
      if (!p.ok || !p.hMonth) return false;
      label = "HIJRI";
      snprintf(b, sizeof(b), "%d.%02d.%d", p.hDay, p.hMonth, p.hYear);
      value = b;
      return true;
    }
    case Prayer: {
      data::Prayer p = data::prayer();
      if (!p.ok) return false;
      for (int d = 0; d < 2; d++)
        for (int i = 0; i < data::kPrayers; i++)
          if (p.at[d][i] > now) {
            long s = p.at[d][i] - now;
            String n = data::kPrayerNames[i];
            n.toUpperCase();
            snprintf(b, sizeof(b), "%s IN %ld:%02ld", n.c_str(), s / 3600, s % 3600 / 60);
            label = b;
            struct tm pt;
            localtime_r(&p.at[d][i], &pt);
            snprintf(b, sizeof(b), "%02d:%02d", pt.tm_hour, pt.tm_min);
            value = b;
            return true;
          }
      return false;
    }
    case Alarm: {
      time_t a = wake::next();
      label = "ALARM";
      if (!a) value = "OFF";
      else {
        struct tm at;
        localtime_r(&a, &at);
        snprintf(b, sizeof(b), "%02d:%02d", at.tm_hour, at.tm_min);
        value = b;
        if (a - now > 20 * 3600) label = String("ALARM ") + kDays[at.tm_wday];
      }
      return true;
    }
    case Ticker: {
      settings::Ticker tk[settings::kMaxTickers];
      if (!settings::tickers(tk)) return false;
      data::Quote q = data::quote(tk[0].symbol);
      if (!q.ok) return false;
      snprintf(b, sizeof(b), "%s %.2f", tk[0].label, q.price);
      label = b;
      float chg = q.prev ? (q.price / q.prev - 1) * 100 : 0;
      snprintf(b, sizeof(b), "%+.2f%%", chg);
      value = b;
      return true;
    }
    case Gauge:
      return gauge::reading(label, value);
    default:
      return false;
  }
}

void draw(const String& label, const String& value) {
  String frame = label + "|" + value + "|" + shiftX + shiftY;
  if (frame == lastFrame) return;
  lastFrame = frame;
  oled.clear();
  // label: 6 px per character, centred on top
  int lw = label.length() * 6 - 1;
  oled.text((Oled::W - lw) / 2 + shiftX, 1 + shiftY, label.c_str(), 1);
  // value: as large as fits (3x up to 7 characters, 2x up to 10)
  int n = value.length(), scale = n <= 6 ? 3 : n <= 10 ? 2 : 1;
  if (scale == 3) scale = 2;  // 3x (21 px) doesn't fit under the label in 32 px
  int vw = n * 6 * scale - scale;
  oled.text((Oled::W - vw) / 2 + shiftX, (scale == 2 ? 14 : 18) + shiftY, value.c_str(), scale);
  oled.show();
}
}  // namespace

const char* itemId(Item i) { return i < kItems ? kIds[i] : ""; }
const char* itemName(Item i) { return i < kItems ? kNames[i] : ""; }
int itemFromId(const char* id) {
  for (int i = 0; i < kItems; i++)
    if (id && !strcmp(id, kIds[i])) return i;
  return -1;
}

void begin() {
  Preferences p;
  p.begin("misc", true);
  mask = p.getUChar("oled", mask);
  p.end();
  probe();
  Serial.printf("OLED %s\n", ok ? "found" : "not found");
}

uint8_t items() { return mask; }

void setItems(uint8_t m) {
  mask = m & ((1 << kItems) - 1);
  Preferences p;
  p.begin("misc", false);
  p.putUChar("oled", mask);
  p.end();
  shownSince = 0;  // show the new choice now
  lastFrame = "";
}

bool present() { return ok; }
String showing() { return on ? nowShowing : String(""); }

void loop(bool night) {
  uint32_t now = millis();
  if (!ok && now - lastProbe > 30000) {  // a module plugged in later
    lastProbe = now;
    probe();
    if (ok) Serial.println("OLED found");
  }
  if (!ok) return;
  if (night || !mask) {  // quiet hours: dark (brief §10 SCREENS-01)
    if (on) oled.power(false);
    on = false;
    nowShowing = "";
    return;
  }
  if (!on) {
    oled.power(true);
    on = true;
    lastFrame = "";
  }
  if (now - lastShift > 180000) {  // burn-in: one pixel around a small square
    lastShift = now;
    static const int8_t path[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    static int k = 0;
    k = (k + 1) % 4;
    shiftX = path[k][0];
    shiftY = path[k][1];
  }
  // the current item, or the next one with something to show
  if (now - shownSince > 6000) {
    shownSince = now;
    for (int tries = 0; tries < kItems; tries++) {
      cur = (cur + 1) % kItems;
      if (mask & (1 << cur)) break;
    }
  }
  String label, value;
  for (int tries = 0; tries < kItems; tries++) {
    if ((mask & (1 << cur)) && content((Item)cur, label, value)) break;
    cur = (cur + 1) % kItems;
    label = value = "";
  }
  nowShowing = label.length() ? label + " " + value : "";
  nowShowing.replace("\x7F", "°");
  draw(label, value);
}
}  // namespace oled_view
