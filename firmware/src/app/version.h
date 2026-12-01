// Firmware version: the release tag (e.g. "v0.2.0") when GitHub Actions builds
// it, "dev" for a local build. Set through KAPSEL_VERSION in platformio.ini.
#pragma once
#include <string.h>

#ifndef KAPSEL_VERSION
#define KAPSEL_VERSION ""
#endif

inline const char* fwVersion() { return KAPSEL_VERSION[0] ? KAPSEL_VERSION : "dev"; }
inline bool fwIsDev() { return KAPSEL_VERSION[0] == 0; }

// The GitHub repository the capsule updates from (brief §10 OTA-01).
#define KAPSEL_REPO "badr42/kapselwerk"
