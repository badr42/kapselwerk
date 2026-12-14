// Ambient light from the GY-302 (BH1750, I²C 0x23), behind the orange star
// on the front panel, and the night-mode decision made from it.
//
// Night mode: the room has been darker than nightOn() for a while -> the
// clock turns red and the backlight goes down; it ends once the room has been
// brighter than dayOn() for a while. The gap and the delay stop it flickering
// at dusk or when a hand passes over the star.
//
// Both levels are settings (saved, editable on the web page): the star's small
// hole lets through far less light than the bare sensor on the bench, so they
// need tuning once it is in the case. Defaults mean "lights off" (2 Dec: a dim
// evening room read under 10 lux and kept the first version stuck in night).
#pragma once
#include <Arduino.h>

namespace light {
constexpr uint32_t kHoldMs = 8000;  // the level must hold this long to switch

bool begin();      // false if no sensor answers; loads the saved levels
void loop();       // reads every 500 ms
bool present();    // answering now
bool lost();       // was there, but no reading for 10 s: night mode is off
float lux();       // smoothed; -1 if no sensor
bool night();       // what the capsule shows: the manual choice if there is one, else the sensor's
bool manual();      // night() is a manual choice (page button or holding RADAR)
// Flips night and day by hand (Badr, 3 Dec). The choice lasts until the room
// agrees with it: forced night ends when the lights go off (the sensor then
// says night too), forced day when they come on; so the next evening is
// automatic again. Flipping back clears it at once.
void toggleManual();
// Morning (Badr, 14 Dec): at 08:00 the capsule leaves night mode whatever the
// room says. Day then holds like a manual day: until the lights come on (the
// sensor agrees), so the evening's lights-off is automatic night again. Does
// nothing if it is already day.
void morning();

float nightOn();   // go to night below this (lux)
float dayOn();     // back to day above this (lux)
// Saves new levels. Returns false (and changes nothing) unless
// 0 <= nightBelow < dayAbove <= 1000.
bool setLevels(float nightBelow, float dayAbove);
}  // namespace light
