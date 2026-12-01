// The round screen as the unit uses it: the clock face and full-screen
// messages (Wi-Fi setup, update progress). Upright at rotation 90 (bench, 30 Nov).
#pragma once
#include <Arduino.h>

namespace display {
void begin();
void brightness(int level);  // 0..255
int brightness();
// A centred title with up to three lines under it.
void message(const char* title, const char* l1 = "", const char* l2 = "", const char* l3 = "");
// Update progress, 0..100, drawn as a bar under the current message.
void progress(int pct);
// The clock face. Redraws only what changed since the last call.
void clock(const struct tm& t, bool synced);
// Night palette: the clock face in dim reds only (light sensor, brief §7).
void setNight(bool on);
bool night();
// Forces the next clock() to redraw everything.
void invalidate();
}  // namespace display
