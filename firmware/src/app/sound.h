// Sound through the MAX98357A amp (I²S BCLK 16, LRC 17, DIN 18; DEC-02).
//
// Synthesis is Pultwerk01's (desk_display.py Sound._tone): each note gets an
// 8 ms attack and a soft release; voice "sine" is a soft sine with a little
// second harmonic, "chip" a band-limited 25 % pulse. Volume 0-100 follows
// Pultwerk01's curve, (v/100)^1.6.
//
// A task on core 0 plays while the screen carries on. Between sounds the I²S
// driver is removed and BCLK held low, so the amp shuts down: silent at boot
// and no hiss at idle (wiring chart v2 §6 step 7).
#pragma once
#include <Arduino.h>

namespace sound {
enum Pattern {
  Chime,  // the wake-up: C5 E5 G5 C6, soft sine (Kapselwerk's, gentler than Pultwerk01's siren)
  Key,    // a tick (Pultwerk01's "key")
  Boot,   // Pultwerk01's chiptune start-up
};

void begin();
// Plays a pattern once at this volume (0-100). Returns at once.
void play(Pattern p, int volume);
// The alarm: the chime over and over, its volume rising from a quarter of
// `volume` to `volume` over the first minute, until stopAlarm().
void startAlarm(int volume);
void stopAlarm();
bool busy();
}  // namespace sound
