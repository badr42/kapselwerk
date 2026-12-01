// Kapselwerk unit firmware.
//
// This first version is the base everything else builds on: Wi-Fi (with the
// setup hotspot), the time from the network, a clock on the round screen,
// the knobs, and updates from GitHub Releases with rollback. The screens of
// brief §7 (date, prayer, Hijri, weather, prices, photos, radar...) arrive as
// updates on top of this.
//
// Knobs for now: turn NEXT = screen brightness (day and night are kept
// apart); press NEXT = show the address, version and update state for 8 s.
// RADAR does nothing yet.
//
// Night mode (Badr, 2 Dec): when the light sensor says the room is dark, the
// clock turns red and the backlight drops to the night level.

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>

#include "display.h"
#include "knobs.h"
#include "light.h"
#include "pins.h"
#include "updater.h"
#include "version.h"
#include "web.h"
#include "wifi_setup.h"

namespace {
bool online = false;
uint32_t infoUntil = 0;
int dayLevel = 200, nightLevel = 12;  // backlight, 0..255; saved
uint32_t levelChangedAt = 0;           // save a few seconds after the knob stops

void loadLevels() {
  Preferences p;
  p.begin("display", true);
  dayLevel = p.getInt("day", dayLevel);
  nightLevel = p.getInt("night", nightLevel);
  p.end();
}

void saveLevels() {
  Preferences p;
  p.begin("display", false);
  p.putInt("day", dayLevel);
  p.putInt("night", nightLevel);
  p.end();
}

void applyMode() {
  bool n = light::night();
  display::setNight(n);
  display::brightness(n ? nightLevel : dayLevel);
}

bool timeSynced(struct tm& t) {
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return t.tm_year + 1900 >= 2025;
}

void runUpdate(bool fromButton) {
  if (!online) return;
  display::message("UPDATES", "Checking GitHub");
  updater::Check c = updater::check();
  String note = c.message;
  if (c.newer) {
    // Returns only on failure; on success the board restarts into the new build.
    note = "update to " + c.latest + " failed: " + updater::install(c.latest);
    display::message("UPDATE FAILED", c.latest.c_str(), "still on", fwVersion());
    delay(4000);
  } else if (fromButton) {
    display::message("UPDATES", c.message.c_str());
    delay(2500);
  }
  web::setLastCheck(note);
  display::invalidate();
}

void showInfo() {
  String ip = WiFi.localIP().toString();
  String fw = String(fwVersion()) + " " + updater::bootState();
  display::message("KAPSELWERK", ip.c_str(), "kapselwerk.local", fw.c_str());
  infoUntil = millis() + 8000;
}
}  // namespace

void setup() {
  // Silent at boot: no I²S clock, so the amp stays shut down.
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);

  Serial.begin(115200);
  Serial.printf("\nKapselwerk %s (%s)\n", fwVersion(), updater::bootState());
  updater::rolledBack();  // logs it once if the last update was undone

  loadLevels();
  display::begin();
  display::brightness(dayLevel);
  display::message("KAPSELWERK", fwVersion());
  knobs::begin();
  light::begin();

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
  display::invalidate();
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

  light::loop();
  if (light::night() != display::night()) applyMode();
  int turns = knobs::takeTurns();
  if (turns) {
    int& lvl = light::night() ? nightLevel : dayLevel;
    lvl = constrain(lvl + turns * (light::night() ? 2 : 16), 8, 255);
    display::brightness(lvl);
    levelChangedAt = millis();
  }
  if (levelChangedAt && millis() - levelChangedAt > 3000) {
    levelChangedAt = 0;
    saveLevels();
  }
  if (knobs::next() == knobs::Press::Short) showInfo();
  knobs::radar();  // read so it debounces; no job yet

  static uint32_t lastTick = 0;
  if (infoUntil && (int32_t)(millis() - infoUntil) >= 0) {
    infoUntil = 0;
    display::invalidate();
  }
  if (!infoUntil && millis() - lastTick >= 250) {
    lastTick = millis();
    struct tm t;
    bool synced = timeSynced(t);
    display::clock(t, synced);
  }
  delay(2);
}
