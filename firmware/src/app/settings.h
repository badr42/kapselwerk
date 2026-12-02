// Settings changed from the web page and kept across restarts (NVS):
// which screens rotate (order, on/off, seconds), the countdown, the tickers.
#pragma once
#include <Arduino.h>

#include "screens.h"

namespace settings {
struct ScreenCfg {
  screens::Id id;
  bool enabled;
  uint16_t seconds;  // 3..600
};

void begin();
// The rotation, in order (all screens, enabled or not).
int screenCount();
const ScreenCfg& screen(int i);
// Replaces the whole list (order, on/off, seconds) and saves it. Unknown or
// repeated ids are dropped, missing ones (new screens) are appended switched on, and the
// clock can't be switched off (it is the fallback when nothing else has data).
void setScreens(const ScreenCfg* list, int n);
int indexOf(screens::Id id);

// Countdown screen: a label and a date ("YYYY-MM-DD").
struct Countdown {
  char label[17];
  char date[11];
};
Countdown countdown();
void setCountdown(const char* label, const char* date);

// Price screen: up to 8 Yahoo Finance tickers (Pultwerk01's defaults).
constexpr int kMaxTickers = 8;
struct Ticker {
  char symbol[17];
  char label[13];
};
// A copy; safe from any task.
int tickers(Ticker* out);
void setTickers(const Ticker* in, int n);

// Plane radar: centred on home (brief §6 item 6) or a chosen point; range in
// nautical miles from the centre to the outer ring (Pultwerk01's radius_nm).
struct Radar {
  bool home = true;
  float lat = 0, lon = 0;
  int radiusNm = 20;
};
Radar radar();  // safe from any task
void setRadar(const Radar& r);
}  // namespace settings
