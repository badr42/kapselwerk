// Kapselwerk unit firmware: a nightstand clock radio (brief §10 SCREENS-01).
//
// Day: the round screen rotates through the screens switched on in the
// settings (order and seconds each set on the web page; default clock,
// weather, forecast, air quality, UV, wind, sun at 20 s; screens with no data
// yet are skipped). Turning the knob jumps between them; a short press pauses
// on the current one (press again to resume). The page has the same buttons. The gauge shows the outdoor temperature and the
// OLED names it.
//
// Night (the light sensor says the room is dark): a dim red clock; a knob
// press or turn shows more for 10 s, still dim and red. The OLED is off and
// the needle doesn't move.
//
// Under it all: Wi-Fi with the setup hotspot, network time, and updates from
// GitHub Releases with rollback (brief §10 OTA-01).

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "control.h"
#include "data.h"
#include "display.h"
#include "gauge.h"
#include "knobs.h"
#include "light.h"
#include "photos.h"
#include "pins.h"
#include "screens.h"
#include "settings.h"
#include "updater.h"
#include "version.h"
#include "web.h"
#include "wifi_setup.h"

namespace {
constexpr uint32_t kNightDetailMs = 10000;

bool online = false;
int current = screens::Clock;
bool paused = false;
uint32_t switchedAt = 0;
uint32_t detailUntil = 0;  // night: showing the fuller view until then
bool redraw = true;
int lastMinute = -1, lastSecond = -1;
uint32_t lastSlowRedraw = 0;

bool timeNow(struct tm& t) {
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return t.tm_year + 1900 >= 2025;
}

// Next (dir = +1) or previous (-1) screen in the settings' order that is
// switched on and has something to show.
void step(int dir) {
  int n = settings::screenCount();
  int i = settings::indexOf((screens::Id)current);
  if (i < 0) i = 0;
  for (int k = 0; k < n; k++) {
    i = (i + dir + n) % n;
    const settings::ScreenCfg& c = settings::screen(i);
    if (c.enabled && screens::hasData(c.id)) {
      current = c.id;
      break;
    }
  }
  screens::enter((screens::Id)current);
  switchedAt = millis();
  redraw = true;
}

uint32_t secondsMs() {
  int i = settings::indexOf((screens::Id)current);
  return (i < 0 ? 20 : settings::screen(i).seconds) * 1000UL;
}

int tickerCount() {
  settings::Ticker t[settings::kMaxTickers];
  return settings::tickers(t);
}

// How long the current screen stays: the price screen shows each ticker for
// its seconds (as Pultwerk01's "seconds each").
uint32_t currentMs() {
  uint32_t ms = secondsMs();
  if (current == screens::Price) ms *= max(1, tickerCount());
  return ms;
}

void runUpdate(bool fromButton) {
  if (!online) return;
  display::message("UPDATES", "CHECKING GITHUB");
  updater::Check c = updater::check();
  String note = c.message;
  if (c.newer) {
    // Returns only on failure; on success the board restarts into the new build.
    note = "update to " + c.latest + " failed: " + updater::install(c.latest);
    display::message("UPDATE FAILED", c.latest.c_str(), "STILL ON", fwVersion());
    delay(4000);
  } else if (fromButton) {
    String up = c.ok ? "UP TO DATE" : "COULD NOT CHECK";
    display::message("UPDATES", up.c_str(), fwVersion());
    delay(2500);
  }
  web::setLastCheck(note);
  redraw = true;
}

void render() {
  struct tm t;
  bool synced = timeNow(t);
  uint32_t now = millis();
  bool night = display::night();
  bool detail = night && detailUntil && (int32_t)(now - detailUntil) < 0;
  if (night && detailUntil && !detail) {
    detailUntil = 0;
    redraw = true;
  }

  // The price screen steps through the tickers.
  if (!night && current == screens::Price) {
    static int lastTicker = -1;
    int idx = (now - switchedAt) / max(1000UL, (unsigned long)secondsMs());
    if (idx != lastTicker) {
      lastTicker = idx;
      screens::setTicker(idx);
      redraw = true;
    }
  }

  // What needs a fresh frame: the clock's seconds dot every second in the day,
  // the minute at night, and other screens every 5 s (data, sun position).
  bool clockDay = !night && current == screens::Clock;
  if (clockDay && t.tm_sec != lastSecond) redraw = true;
  if (t.tm_min != lastMinute) redraw = true;
  if (!night && current != screens::Clock && now - lastSlowRedraw > 5000) redraw = true;
  if (!redraw) return;
  redraw = false;
  lastSecond = t.tm_sec;
  lastMinute = t.tm_min;
  lastSlowRedraw = now;

  if (night) {
    if (detail) screens::nightDetail(t, synced);
    else screens::nightClock(t, synced);
  } else {
    screens::draw((screens::Id)current, t, synced);
    if (paused) screens::pauseMark();
  }
  display::push();
}
}  // namespace

void setup() {
  // Silent at boot: no I²S clock, so the amp stays shut down.
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);

  Serial.begin(115200);
  Serial.printf("\nKapselwerk %s (%s)\n", fwVersion(), updater::bootState());
  updater::rolledBack();  // logs it once if the last update was undone

  display::begin();
  display::message("KAPSELWERK", fwVersion());
  settings::begin();
  photos::begin();
  knobs::begin();
  light::begin();
  gauge::begin();

  online = wifi::connectSaved();
  if (!online) {
    wifi::startPortal();
    return;
  }
  Serial.printf("Wi-Fi %s, %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
  configTzTime("<+03>-3", "pool.ntp.org", "time.google.com");  // Asia/Riyadh, UTC+3, no DST
  web::begin();
  // Brief §10 OTA-01: check at every start. A local "dev" build waits for the button.
  if (!fwIsDev()) runUpdate(false);
  else web::setLastCheck("dev build: press Update now to install the latest release");
  data::begin();
  switchedAt = millis();
  redraw = true;
}

void loop() {
  updater::confirmLoop();

  if (wifi::portalActive()) {
    wifi::portalLoop();
    delay(2);
    return;
  }

  web::loop();
  if (web::takeUpdateRequest()) runUpdate(true);

  // Day / night from the light sensor
  light::loop();
  if (light::night() != display::night()) {
    display::setNight(light::night());
    display::applyLevel();
    detailUntil = 0;
    redraw = true;
  }
  bool night = display::night();

  // Knob
  int turns = knobs::takeTurns();
  knobs::Press press = knobs::next();
  knobs::radar();  // read so it debounces; the plane radar comes in v0.8
  if (night) {
    if (turns || press != knobs::Press::None) {
      detailUntil = millis() + kNightDetailMs;  // a press (or turn) wakes the fuller view
      redraw = true;
    }
  } else {
    if (turns) step(turns > 0 ? 1 : -1);
    if (press == knobs::Press::Short) control::togglePause();
    // A long press will set the alarm (v0.7).
  }

  // Day rotation
  if (!night && !paused && millis() - switchedAt >= currentMs()) step(1);
  // A screen switched off on the page, or whose data went away, gives way:
  // to the next one, or the clock if nothing else can show.
  if (!night) {
    int i = settings::indexOf((screens::Id)current);
    bool on = i >= 0 && settings::screen(i).enabled;
    if (!on || !screens::hasData((screens::Id)current)) {
      step(1);
      if (!screens::hasData((screens::Id)current)) current = screens::Clock;
    }
  }

  render();

  static uint32_t lastGauge = 0;
  if (millis() - lastGauge >= 250) {
    lastGauge = millis();
    gauge::loop(night);
  }
  delay(2);
}

namespace control {
void next() { step(1); }
void prev() { step(-1); }
void togglePause() {
  ::paused = !::paused;
  switchedAt = millis();
  redraw = true;
}
bool paused() { return ::paused; }
void show(screens::Id id) {
  if (id < 0 || id >= screens::kCount) return;
  ::current = id;
  screens::enter(id);
  switchedAt = millis();
  redraw = true;
}
screens::Id current() { return (screens::Id)::current; }
}  // namespace control
