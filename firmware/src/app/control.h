// What the knob does, for the web page's buttons too (main.cpp implements it).
// Called from loop() only: the web server runs in loop().
#pragma once
#include "screens.h"

namespace control {
void next();
void prev();
void togglePause();
bool paused();
void show(screens::Id id);  // jump to it (and keep the rotation going from there)
screens::Id current();
// The plane radar on the RADAR key (and the page).
void toggleRadar();
bool radarOn();
}  // namespace control
