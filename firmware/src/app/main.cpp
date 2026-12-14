// Kapselwerk unit firmware: a nightstand clock radio (brief §10 SCREENS-01).
//
// Day: the round screen rotates through the screens switched on in the
// settings (order and seconds each set on the web page; default clock,
// weather, forecast, air quality, UV, wind, sun at 20 s; screens with no data
// yet are skipped). Turning the knob jumps between them; a short press pauses
// on the current one (press again to resume). The page has the same buttons. The gauge shows the outdoor temperature and the
// OLED shows the items chosen on the page.
//
// Night (the light sensor says the room is dark): a dim red clock; a knob
// press or turn shows more for 10 s, still dim and red. The OLED is off and
// the needle doesn't move. At 08:00 it goes to day whatever the room says
// (light.h morning()).
//
// Alarm (alarm.h): hold the knob to set it (turn for the hour, press, turn for
// the minutes, press; hold again to switch it off). Before it rings the screen
// brightens like a sunrise; while it rings, press to snooze, hold (or press
// RADAR) to stop.
//
// RADAR key: press = the plane radar (on top of whatever shows; off again
// with another press, or by itself after 15 min); double click or hold =
// night/day by hand (light.h: it lasts until the room agrees).
//
// Under it all: Wi-Fi with the setup hotspot, network time, and updates from
// GitHub Releases with rollback (brief §10 OTA-01).

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#include "alarm.h"
#include "control.h"
#include "data.h"
#include "display.h"
#include "gauge.h"
#include "knobs.h"
#include "light.h"
#include "oled_view.h"
#include "photos.h"
#include "pins.h"
#include "screens.h"
#include "settings.h"
#include "sound.h"
#include "updater.h"
#include "version.h"
#include "web.h"
#include "wifi_setup.h"

namespace {
constexpr uint32_t kNightDetailMs = 10000;
constexpr int kMorningHour = 8;  // night mode ends at 08:00 every day (Badr, 14 Dec)

bool online = false;
int current = screens::Clock;
bool paused = false;
uint32_t switchedAt = 0;
uint32_t detailUntil = 0;  // night: showing the fuller view until then
bool redraw = true;
int lastMinute = -1, lastSecond = -1;
uint32_t lastSlowRedraw = 0;

// Plane radar
constexpr uint32_t kRadarMaxMs = 15 * 60000UL;  // a nightstand: don't leave it on all night
bool radarShown = false;
uint32_t radarSince = 0;

void setRadar(bool on) {
  radarShown = on;
  radarSince = millis();
  data::radarActive(on);
  redraw = true;
}

// Setting the alarm with the knob
constexpr uint32_t kSetTimeoutMs = 15000;
bool setting = false;
int setField = 0, setHour = 6, setMinute = 30;
uint32_t setTouched = 0;
uint32_t noticeUntil = 0;  // "ALARM ON 06:30" / "ALARM OFF" for a moment
char noticeTitle[24] = "", noticeTime[8] = "";

void showNotice(const char* title, const char* time) {
  strlcpy(noticeTitle, title, sizeof(noticeTitle));
  strlcpy(noticeTime, time ? time : "", sizeof(noticeTime));
  noticeUntil = millis() + 2500;
  redraw = true;
}

void startSetting() {
  const wake::Config& c = wake::config();
  setting = true;
  setField = 0;
  setHour = c.hour;
  setMinute = c.minute;
  setTouched = millis();
  redraw = true;
}

void finishSetting(bool enable) {
  wake::Config c = wake::config();
  c.enabled = enable;
  if (enable) {
    c.hour = setHour;
    c.minute = setMinute;
  }
  wake::setConfig(c);
  setting = false;
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", setHour, setMinute);
  showNotice(enable ? "ALARM ON" : "ALARM OFF", enable ? hm : "");
}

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

  // The alarm and the knob's setting screen come before everything else.
  wake::State as = wake::state();
  if (noticeUntil && (int32_t)(now - noticeUntil) >= 0) {
    noticeUntil = 0;
    redraw = true;
  }
  static uint32_t lastAlarmFrame = 0;
  if (radarShown && !setting && !noticeUntil && as != wake::State::Ringing && as != wake::State::Sunrise) {
    static uint32_t lastRadarFrame = 0;
    if (!redraw && now - lastRadarFrame < 250) return;  // planes glide between reports
    redraw = false;
    lastRadarFrame = now;
    lastMinute = -1;
    screens::radar();
    display::push();
    return;
  }
  if (setting || noticeUntil || as == wake::State::Ringing || as == wake::State::Sunrise) {
    // ringing breathes (a frame every 100 ms), the sunrise brightens (every second)
    uint32_t every = as == wake::State::Ringing && !setting && !noticeUntil ? 100 : 1000;
    if (!redraw && now - lastAlarmFrame < every) return;
    redraw = false;
    lastAlarmFrame = now;
    lastMinute = -1;  // the normal face redraws fully afterwards
    if (setting) screens::alarmSet(setHour, setMinute, setField);
    else if (noticeUntil) screens::notice(noticeTitle, noticeTime);
    else if (as == wake::State::Ringing) screens::alarmRinging(t);
    else screens::alarmSunrise(t, wake::sunriseProgress());
    display::push();
    return;
  }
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
  if (as == wake::State::Snoozed) screens::snoozeMark(wake::next());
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
  sound::begin();
  wake::begin();
  knobs::begin();
  light::begin();
  gauge::begin();
  oled_view::begin();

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

  // The alarm runs on the clock, once it's set
  struct tm lt;
  bool clockSet = timeNow(lt);
  if (clockSet) wake::loop(time(nullptr));

  // 08:00: out of night mode, whatever the room says (once a day, so a hand
  // switch back to night after 8 stays; a restart during 8:xx applies it too)
  static int morningDay = -1;
  if (clockSet && lt.tm_hour == kMorningHour && lt.tm_yday != morningDay) {
    morningDay = lt.tm_yday;
    light::morning();
  }
  wake::State as = wake::state();
  static wake::State lastAs = wake::State::Idle;
  if (as != lastAs) {
    if (as == wake::State::Idle || as == wake::State::Snoozed) display::applyLevel();  // back to day/night level
    if (as == wake::State::Ringing) display::brightness(display::dayLevel());
    lastAs = as;
    redraw = true;
  }
  if (as == wake::State::Sunrise) {
    // the backlight climbs from the night level to the day level
    float f = wake::sunriseProgress();
    display::brightness(display::nightLevel() + (display::dayLevel() - display::nightLevel()) * f);
  }

  // Knob (and RADAR, which stops a ringing alarm)
  int turns = knobs::takeTurns();
  knobs::Press press = knobs::next();
  knobs::Press radar = knobs::radar();
  if (as != wake::State::Ringing && as != wake::State::Snoozed && !setting) {
    if (radar == knobs::Press::Short) control::toggleRadar();
    else if (radar == knobs::Press::Long || radar == knobs::Press::Double) {
      light::toggleManual();
      showNotice(light::night() ? "NIGHT" : "DAY", "");
    }
  }
  if (radarShown && millis() - radarSince > kRadarMaxMs) setRadar(false);
  // with the radar up, the knob's turn and press close it first
  if (radarShown && as == wake::State::Idle && !setting && (turns || press == knobs::Press::Short)) {
    setRadar(false);
    turns = 0;
    press = knobs::Press::None;
  }
  if (as == wake::State::Ringing) {
    if (press == knobs::Press::Short) wake::snooze();
    else if (press == knobs::Press::Long || radar != knobs::Press::None) wake::stop();
  } else if (as == wake::State::Snoozed && (press == knobs::Press::Long || radar != knobs::Press::None)) {
    wake::stop();
    showNotice("ALARM STOPPED", "");
  } else if (setting) {
    if (turns) {
      if (setField == 0) setHour = ((setHour + turns) % 24 + 24) % 24;
      else setMinute = ((setMinute + turns) % 60 + 60) % 60;
      setTouched = millis();
      redraw = true;
    }
    if (press == knobs::Press::Short) {
      if (setField == 0) {
        setField = 1;
        setTouched = millis();
        redraw = true;
      } else {
        finishSetting(true);
      }
    } else if (press == knobs::Press::Long) {
      finishSetting(false);
    } else if (millis() - setTouched > kSetTimeoutMs) {
      setting = false;  // left alone: no change
      redraw = true;
    }
  } else if (press == knobs::Press::Long) {
    startSetting();
  } else if (night) {
    if (turns || press != knobs::Press::None) {
      detailUntil = millis() + kNightDetailMs;  // a press (or turn) wakes the fuller view
      redraw = true;
    }
  } else {
    if (turns) step(turns > 0 ? 1 : -1);
    if (press == knobs::Press::Short) control::togglePause();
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
    oled_view::loop(night);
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
void toggleRadar() { setRadar(!radarShown); }
bool radarOn() { return radarShown; }
}  // namespace control
