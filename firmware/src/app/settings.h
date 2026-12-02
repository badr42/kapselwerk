// Settings changed from the web page and kept across restarts (NVS).
// For now: which screens rotate, in what order, and for how long each.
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
// repeated ids are dropped, missing ones are appended switched off, and the
// clock can't be switched off (it is the fallback when nothing else has data).
void setScreens(const ScreenCfg* list, int n);
int indexOf(screens::Id id);
}  // namespace settings
