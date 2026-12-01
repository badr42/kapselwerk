// Wi-Fi: join the saved network, or open the Kapselwerk-Setup hotspot with a
// captive setup page (brief §7: same flow as Pultwerk01's wifi_setup.py).
#pragma once
#include <Arduino.h>

namespace wifi {
// Tries the saved network for up to 20 s. Returns true when connected.
bool connectSaved();
// Opens the setup hotspot. Call portalLoop() from loop() until the board
// restarts on a saved network.
void startPortal();
void portalLoop();
bool portalActive();
void forget();
String savedSsid();
}  // namespace wifi
