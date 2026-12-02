// What the round screen shows (brief §10 SCREENS-01). Each draw function
// paints the whole canvas in the current theme; the caller pushes it.
#pragma once
#include <time.h>

namespace screens {
enum Id { Clock, Weather, Forecast, Air, Uv, Wind, Sun, kCount };

// Day rotation order. A screen with no data yet is skipped.
bool hasData(Id id);
void draw(Id id, const struct tm& now, bool synced);
// Short labels for the page and the log.
const char* name(Id id);

// Night: the dim red clock, and the fuller view a knob press shows for ~10 s.
void nightClock(const struct tm& now, bool synced);
void nightDetail(const struct tm& now, bool synced);

// A small mark at the bottom of the face while the rotation is paused.
void pauseMark();
}  // namespace screens
