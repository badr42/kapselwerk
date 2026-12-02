#include "alarm.h"

#include <Preferences.h>

#include "sound.h"

namespace wake {
namespace {
constexpr uint32_t kRingMaxS = 10 * 60;  // give up ringing after 10 minutes

Config cfg;
State st = State::Idle;
time_t ringAt = 0;       // the occurrence being handled (sunrise end / ring start)
time_t ringStarted = 0;  // when ringing began
time_t snoozeUntil = 0;
time_t lastHandled = 0;  // an occurrence already rung (or stopped), not to start again
float progress = 0;

void save() {
  Preferences p;
  p.begin("alarm", false);
  p.putBytes("cfg", &cfg, sizeof(cfg));
  p.end();
}

// The next occurrence at or after `from` on an enabled day, or 0.
time_t nextFrom(time_t from) {
  if (!cfg.enabled || !(cfg.days & 0x7F)) return 0;
  struct tm t;
  localtime_r(&from, &t);
  for (int d = 0; d < 8; d++) {
    struct tm c = t;
    c.tm_mday += d;
    c.tm_hour = cfg.hour;
    c.tm_min = cfg.minute;
    c.tm_sec = 0;
    c.tm_isdst = -1;
    time_t when = mktime(&c);  // normalises the day and sets tm_wday
    if (when >= from && (cfg.days & (1 << c.tm_wday))) return when;
  }
  return 0;
}

void ring(time_t now) {
  st = State::Ringing;
  ringStarted = now;
  sound::startAlarm(cfg.volume);
  Serial.println("Alarm ringing");
}
}  // namespace

void begin() {
  Preferences p;
  p.begin("alarm", true);
  if (p.getBytesLength("cfg") == sizeof(cfg)) p.getBytes("cfg", &cfg, sizeof(cfg));
  p.end();
}

const Config& config() { return cfg; }

void setConfig(const Config& c) {
  cfg = c;
  cfg.hour %= 24;
  cfg.minute %= 60;
  cfg.days &= 0x7F;
  cfg.sunriseMin = min((int)cfg.sunriseMin, 60);
  cfg.snoozeMin = constrain((int)cfg.snoozeMin, 1, 30);
  cfg.volume = min((int)cfg.volume, 100);
  save();
  // a change while idle or in a sunrise starts over from the new time
  if (st == State::Sunrise || st == State::Idle) {
    st = State::Idle;
    lastHandled = 0;
  }
}

time_t next() {
  if (st == State::Snoozed) return snoozeUntil;
  return nextFrom(time(nullptr) + (st == State::Ringing ? 60 : 0));
}

float sunriseProgress() { return progress; }
State state() { return st; }

void loop(time_t now) {
  switch (st) {
    case State::Idle: {
      // look one sunrise ahead
      time_t at = nextFrom(now - 30);  // a little slack so a busy loop doesn't skip the minute
      if (!at || at == lastHandled) {
        // already handled this one: look for the following one
        at = at ? nextFrom(at + 60) : 0;
        if (!at) return;
      }
      long lead = cfg.sunriseMin * 60L;
      if (now >= at - lead && now < at + 60) {
        ringAt = at;
        if (lead && now < at) {
          st = State::Sunrise;
          Serial.println("Alarm sunrise");
        } else {
          ring(now);
        }
      }
      break;
    }
    case State::Sunrise: {
      long lead = max(1L, cfg.sunriseMin * 60L);
      progress = constrain(1.0f - (float)(ringAt - now) / lead, 0.0f, 1.0f);
      if (now >= ringAt) ring(now);
      break;
    }
    case State::Ringing:
      if (now - ringStarted > (time_t)kRingMaxS) stop();
      break;
    case State::Snoozed:
      if (now >= snoozeUntil) ring(now);
      break;
  }
}

void snooze() {
  if (st != State::Ringing) return;
  sound::stopAlarm();
  st = State::Snoozed;
  snoozeUntil = time(nullptr) + cfg.snoozeMin * 60;
  Serial.printf("Alarm snoozed for %d min\n", cfg.snoozeMin);
}

void stop() {
  if (st == State::Idle) return;
  sound::stopAlarm();
  lastHandled = ringAt;
  st = State::Idle;
  progress = 0;
  Serial.println("Alarm stopped");
}
}  // namespace wake
