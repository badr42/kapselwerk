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
  Retro,  // the alarm's beep: two groups of four 2 kHz square-wave beeps, like a digital alarm clock
  Chime,  // a soft C5 E5 G5 C6 sine chime (the alarm's sound in v0.7)
  Key,    // a tick (Pultwerk01's "key")
  Boot,   // Pultwerk01's chiptune start-up
};

void begin();
// Plays a pattern once at this volume (0-100). Returns at once.
void play(Pattern p, int volume);
// The alarm (Badr, 3 Dec: retro): a 2 kHz square-wave beep, as a digital
// alarm clock. Beep-beep for 20 s, then beep-beep-beep-beep, and after 40 s
// the same with shorter pauses; the volume rises from a quarter of `volume` to
// `volume` over the first minute; until stopAlarm().
void startAlarm(int volume);
void stopAlarm();
bool busy();
}  // namespace sound
