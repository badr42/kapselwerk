// Ambient light from the GY-302 (BH1750, I²C 0x23), behind the orange star
// on the front panel, and the night-mode decision made from it.
//
// Night mode: the room has been dark (under kNightOnLux) for a while -> the
// clock turns red and the backlight goes down; it ends once the room has been
// bright (over kNightOffLux) for a while. The gap and the delays stop it
// flickering at dusk or when a hand passes over the star.
#pragma once
#include <Arduino.h>

namespace light {
constexpr float kNightOnLux = 3.0f;
constexpr float kNightOffLux = 10.0f;
constexpr uint32_t kHoldMs = 8000;  // the level must hold this long to switch

bool begin();      // false if no sensor answers
void loop();       // reads every 500 ms
bool present();
float lux();       // smoothed; -1 if no sensor
bool night();
}  // namespace light
