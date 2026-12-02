// The round screen: a PSRAM canvas pushed whole at 80 MHz, upright at
// rotation 90 (bench, 30 Nov), with a day and a night (dim red) palette.
#pragma once
#include <Arduino.h>

#include "canvas.h"

struct Theme {
  uint16_t bg, fg, dim, faint, accent;
};

namespace display {
void begin();
void brightness(int level);  // backlight 0..255, right now
int brightness();
// Saved backlight levels for the day and the night (set on the web page);
// applyLevel() sets the one for the current mode.
int dayLevel();
int nightLevel();
void setLevels(int day, int night);
void applyLevel();
Canvas& canvas();
void push();  // sends the canvas to the screen
const Theme& theme();
void setNight(bool on);
bool night();
// A full-screen message (setup, updates), drawn and pushed at once.
void message(const char* title, const char* l1 = "", const char* l2 = "", const char* l3 = "");
// Update progress 0..100 under the current message.
void progress(int pct);
}  // namespace display
