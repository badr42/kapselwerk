// What the round screen shows (brief §10 SCREENS-01). Each draw function
// paints the whole canvas in the current theme; the caller pushes it.
#pragma once
#include <time.h>

namespace screens {
// Numbers are stored in the settings: add new screens at the end, before kCount.
enum Id { Clock, Weather, Forecast, Air, Uv, Wind, Sun, Prayer, Hijri, Moon, Calendar, Countdown, Price, Photo, kCount };

// Day rotation order. A screen with no data yet is skipped.
bool hasData(Id id);
// Called when a screen comes up (rotation, knob, page): the photo screen
// loads its next photo here.
void enter(Id id);
// The price screen shows one ticker at a time; main picks which.
void setTicker(int index);
void draw(Id id, const struct tm& now, bool synced);
// Short labels for the page and the log.
const char* name(Id id);

// Night: the dim red clock, and the fuller view a knob press shows for ~10 s.
void nightClock(const struct tm& now, bool synced);
void nightDetail(const struct tm& now, bool synced);

// The plane radar (RADAR key), Pultwerk01's slide_radar; works in both palettes.
void radar();

// A small mark at the bottom of the face while the rotation is paused.
void pauseMark();

// The alarm (alarm.h). Sunrise: the clock warming from dim red to amber, f = 0..1.
void alarmSunrise(const struct tm& now, float f);
void alarmRinging(const struct tm& now);
// A line at the bottom of the current face while snoozed: "SNOOZE · 06:39".
void snoozeMark(time_t until);
// Setting it with the knob: field 0 = hour, 1 = minute.
void alarmSet(int hour, int minute, int field);
// A short message on the current palette: a label, and a time under it
// (digits and colon only) or nothing.
void notice(const char* title, const char* time);
}  // namespace screens
