// The control page at http://kapselwerk.local: Pultwerk01's page (web_ui.html)
// adapted to Kapselwerk (firmware/web/index.html, built into the firmware),
// and its JSON API (brief §7), same shape as Pultwerk01's web.py:
//
//   GET  /                   the page (gzip)
//   GET  /api/state          settings + catalogue + status
//   GET  /api/status         live status (the page polls it every 2 s)
//   GET  /api/screen.bmp     what the round screen shows, 180 x 180
//   POST /api/settings       partial settings JSON, applied and saved; returns the settings
//   POST /api/action         {"name": "next"|"prev"|"pause"|"show"|"show_photo"|"radar"|"toggle_night"|"sound_test"|"alarm_snooze"|"alarm_stop"|"update"|"restart"|"wifi_forget", "arg": ...}
//   POST /api/update/upload  a firmware.bin (multipart), installed, then restart
//   GET  /api/photos         {"photos": [{name, size, mtime}], "free_kb", "total_kb"}, newest first
//   GET  /api/photos/thumb?name=   the photo itself (360 px JPEG)
//   POST /api/photos         a JPEG (multipart field "photo"; the page crops and shrinks it first)
//   DELETE /api/photos?name=       delete one
#pragma once
#include <Arduino.h>

namespace web {
void begin();
void loop();
// Set by "Update now"; main's loop() runs the check outside the request.
bool takeUpdateRequest();
void setLastCheck(const String& s);
}  // namespace web
