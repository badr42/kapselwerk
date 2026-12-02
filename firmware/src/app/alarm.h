// The wake-up alarm (brief §10 SCREENS-01). Namespace "wake": "alarm" is
// taken by the C library's alarm().
//
//   sunrise  for `sunriseMin` minutes before the alarm, the screen brightens
//            from the night level to the day level and the clock warms from
//            dim red to amber (works in the dark, which is the point)
//   ringing  the chime through the amp, rising over the first minute; stops
//            by itself after 10 min
//   snooze   a knob press while ringing: quiet for `snoozeMin`, then again
//   stop     holding the knob, or a RADAR press, while ringing or snoozed
//
// Set by holding the knob (main.cpp) or on the page. Saved in NVS.
#pragma once
#include <Arduino.h>
#include <time.h>

namespace wake {
struct Config {
  bool enabled = false;
  uint8_t hour = 6, minute = 30;
  uint8_t days = 0x7F;  // bit 0 = Sunday ... bit 6 = Saturday
  uint8_t sunriseMin = 10;  // 0 = no sunrise
  uint8_t snoozeMin = 9;
  uint8_t volume = 60;  // 0-100
};

enum class State { Idle, Sunrise, Ringing, Snoozed };

void begin();
const Config& config();
void setConfig(const Config& c);

// Call every loop with the current time (only once the clock is set).
void loop(time_t now);
State state();
// 0..1 through the sunrise (while State::Sunrise).
float sunriseProgress();
// When the alarm next rings (0 if off or no day chosen); while snoozed, the
// end of the snooze.
time_t next();

void snooze();
void stop();
}  // namespace wake
