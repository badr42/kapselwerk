// The capsule's own page at http://kapselwerk.local (normal mode only):
// status, "Update now", a firmware upload as a fallback, forget Wi-Fi, restart.
// The full control page (web_ui.html and its JSON API, brief §7) comes later.
#pragma once
#include <Arduino.h>

namespace web {
void begin();
void loop();
// Set by "Update now"; main's loop() runs the check outside the request.
bool takeUpdateRequest();
void setLastCheck(const String& s);
}  // namespace web
