// Photos, as Pultwerk01's (desk_display.py class Photos): stored on the
// capsule, a new one each time the photo screen comes round, in a shuffled
// order; a fresh upload comes up next; one picked on the page shows now.
//
// Storage: LittleFS in the 3.4 MB data partition (the "spiffs" entry of
// default_16MB.csv), in /photos. The page sends 360 x 360 baseline JPEGs
// (cropped and shrunk on the phone), about 30-60 KB each.
#pragma once
#include <Arduino.h>

#include "canvas.h"

namespace photos {
constexpr size_t kMaxBytes = 400 * 1024;  // per photo; the page sends far less

bool begin();  // mounts the filesystem (formats it the first time)
int count();
size_t freeBytes();
size_t totalBytes();

struct Info {
  String name;
  size_t size;
  time_t mtime;
};
// Newest first.
int list(Info* out, int max);

// Upload: begin with the client's file name, write chunks, end. end() returns
// the stored name, or empty on failure (and the partial file is removed).
bool uploadBegin(const String& clientName);
bool uploadWrite(const uint8_t* data, size_t len);
String uploadEnd(bool ok);

bool remove(const String& name);
bool exists(const String& name);
String path(const String& name);  // "/photos/<name>"

void pin(const String& name);  // show this one next
// Picks the next photo and decodes it, ready for draw(). False if none works.
bool next();
// Draws the current photo onto the canvas (centred). False if none loaded.
bool draw(Canvas& cv);
}  // namespace photos
