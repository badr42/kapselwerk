// Updates from GitHub Releases (brief §10 OTA-01).
//
// - At every start (release builds only) and from "Update now" on the web
//   page: ask api.github.com for the latest release of KAPSEL_REPO, and if its
//   tag is newer than this build, download its firmware.bin into the other app
//   slot over HTTPS (GitHub's root certificates only) and restart into it.
// - Rollback: a new build starts "pending". It is marked good after it has run
//   for 60 s (Pultwerk01's rule). If it crashes or is reset before then, the
//   bootloader goes back to the previous build.
#pragma once
#include <Arduino.h>

namespace updater {
struct Check {
  bool ok = false;      // reached GitHub and read a release
  bool newer = false;   // that release is newer than this build
  String latest;        // its tag
  String message;       // for the web page and the serial log
};

Check check();
// Downloads and installs the release with this tag. Returns only on failure
// (with the reason); on success the board restarts.
String install(const String& tag);
// Upload from the web page: begin, write chunks, finish.
bool uploadBegin(size_t size);
bool uploadWrite(uint8_t* data, size_t len);
String uploadEnd();
// Call from loop(): marks this build good once it has run 60 s.
void confirmLoop();
// "pending" (on probation), "confirmed", or "factory".
const char* bootState();
// If the last update was rolled back, which one ("v0.2.0", "an upload");
// empty otherwise. Read once at start.
String rolledBack();
}  // namespace updater
