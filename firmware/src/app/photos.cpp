#include "photos.h"

#include <JPEGDEC.h>
#include <LittleFS.h>

#include <algorithm>
#include <vector>

namespace photos {
namespace {
constexpr const char* kDir = "/photos";
bool mounted = false;
int cachedCount = 0;  // count() is asked every loop: no directory scan there
std::vector<String> queue;  // next() takes from the back
String pinned;
File upFile;
String upName, upTmp;
size_t upBytes = 0;

// The decoded current photo, 360 x 360 RGB565 in PSRAM.
uint16_t* frame = nullptr;
int frameW = 0, frameH = 0;
bool haveFrame = false;

String cleanName(const String& in) {
  String base = in;
  int slash = base.lastIndexOf('/');
  if (slash >= 0) base = base.substring(slash + 1);
  int dot = base.lastIndexOf('.');
  if (dot > 0) base = base.substring(0, dot);
  String out;
  for (char c : base) {
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == ' ') out += c;
    if (out.length() >= 40) break;
  }
  out.trim();
  if (out.isEmpty()) out = "photo";
  return out;
}

std::vector<String> names() {
  std::vector<String> v;
  File d = LittleFS.open(kDir);
  if (!d || !d.isDirectory()) return v;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    String n = f.name();
    int s = n.lastIndexOf('/');
    if (s >= 0) n = n.substring(s + 1);
    if (!f.isDirectory() && n.endsWith(".jpg")) v.push_back(n);
  }
  return v;
}

// JPEGDEC hands over decoded blocks; copy them into the frame.
int onBlock(JPEGDRAW* p) {
  for (int y = 0; y < p->iHeight; y++) {
    int fy = p->y + y;
    if (fy < 0 || fy >= frameH) continue;
    for (int x = 0; x < p->iWidth; x++) {
      int fx = p->x + x;
      if (fx >= 0 && fx < frameW) frame[fy * frameW + fx] = p->pPixels[y * p->iWidth + x];
    }
  }
  return 1;
}

bool decode(const String& name) {
  File f = LittleFS.open(path(name), "r");
  if (!f) return false;
  size_t n = f.size();
  if (n == 0 || n > kMaxBytes) return false;
  uint8_t* buf = (uint8_t*)ps_malloc(n);
  if (!buf) return false;
  f.read(buf, n);
  f.close();
  static JPEGDEC jpeg;  // ~17 KB of state: not on the stack
  bool ok = false;
  if (jpeg.openRAM(buf, n, onBlock)) {
    int w = jpeg.getWidth(), h = jpeg.getHeight();
    // Bigger than the screen (an upload that skipped the page's shrink):
    // let the decoder scale it down by 2, 4 or 8.
    int opt = 0, k = 1;
    while ((w / k > Canvas::W * 2 || h / k > Canvas::H * 2) && k < 8) k *= 2;
    if (k == 2) opt = JPEG_SCALE_HALF;
    if (k == 4) opt = JPEG_SCALE_QUARTER;
    if (k == 8) opt = JPEG_SCALE_EIGHTH;
    frameW = min(w / k, (int)Canvas::W);
    frameH = min(h / k, (int)Canvas::H);
    if (!frame) frame = (uint16_t*)ps_malloc(Canvas::W * Canvas::H * 2);
    if (frame) {
      memset(frame, 0, Canvas::W * Canvas::H * 2);
      jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
      ok = jpeg.decode(0, 0, opt) == 1;
    }
    jpeg.close();
  }
  free(buf);
  if (!ok) Serial.printf("Photo %s: could not decode (baseline JPEG only)\n", name.c_str());
  return ok;
}
}  // namespace

String path(const String& name) { return String(kDir) + "/" + name; }

bool begin() {
  // the data partition is labelled "spiffs" in the stock 16 MB table
  mounted = LittleFS.begin(true, "/littlefs", 10, "spiffs");
  if (mounted && !LittleFS.exists(kDir)) LittleFS.mkdir(kDir);
  if (mounted) cachedCount = names().size();
  Serial.printf("Photo storage %s: %u KB free of %u KB, %d photos\n", mounted ? "ready" : "FAILED",
                (unsigned)(freeBytes() / 1024), (unsigned)(totalBytes() / 1024), count());
  return mounted;
}

int count() { return cachedCount; }
size_t freeBytes() { return mounted ? LittleFS.totalBytes() - LittleFS.usedBytes() : 0; }
size_t totalBytes() { return mounted ? LittleFS.totalBytes() : 0; }

int list(Info* out, int max) {
  if (!mounted) return 0;
  std::vector<Info> v;
  for (const String& n : names()) {
    File f = LittleFS.open(path(n), "r");
    if (f) v.push_back({n, f.size(), f.getLastWrite()});
  }
  std::sort(v.begin(), v.end(), [](const Info& a, const Info& b) {
    return a.mtime != b.mtime ? a.mtime > b.mtime : a.name > b.name;
  });
  int k = 0;
  for (; k < (int)v.size() && k < max; k++) out[k] = v[k];
  return k;
}

bool exists(const String& name) { return mounted && LittleFS.exists(path(name)); }

bool uploadBegin(const String& clientName) {
  if (!mounted) return false;
  String base = cleanName(clientName);
  upName = base + ".jpg";
  for (int i = 2; LittleFS.exists(path(upName)); i++) upName = base + "-" + i + ".jpg";  // never overwrite
  upTmp = String(kDir) + "/.upload";
  upFile = LittleFS.open(upTmp, "w");
  upBytes = 0;
  return (bool)upFile;
}

bool uploadWrite(const uint8_t* data, size_t len) {
  if (!upFile) return false;
  upBytes += len;
  // keep 64 KB spare so the filesystem never fills up completely
  if (upBytes > kMaxBytes || freeBytes() < len + 64 * 1024) return false;
  return upFile.write(data, len) == len;
}

String uploadEnd(bool ok) {
  if (upFile) upFile.close();
  if (ok && upBytes > 0) {
    // a JPEG starts with FF D8
    File f = LittleFS.open(upTmp, "r");
    uint8_t sig[2] = {0, 0};
    if (f) f.read(sig, 2);
    f.close();
    ok = sig[0] == 0xFF && sig[1] == 0xD8;
  }
  if (!ok || upBytes == 0) {
    LittleFS.remove(upTmp);
    return "";
  }
  LittleFS.rename(upTmp, path(upName));
  cachedCount = names().size();
  queue.push_back(upName);  // a fresh upload comes up next (Pultwerk01's add_next)
  Serial.printf("Photo saved: %s, %u bytes\n", upName.c_str(), (unsigned)upBytes);
  return upName;
}

bool remove(const String& name) {
  if (!exists(name) || name.indexOf('/') >= 0 || name.startsWith(".")) return false;
  queue.erase(std::remove(queue.begin(), queue.end(), name), queue.end());
  bool ok = LittleFS.remove(path(name));
  cachedCount = names().size();
  return ok;
}

void pin(const String& name) { pinned = name; }

bool next() {
  if (!mounted) return false;
  if (!pinned.isEmpty()) {
    String p = pinned;
    pinned = "";
    if (exists(p) && decode(p)) return haveFrame = true;
  }
  for (int tries = 0; tries < 2; tries++) {
    if (queue.empty()) {
      queue = names();
      // shuffle (Pultwerk01's default)
      for (int i = (int)queue.size() - 1; i > 0; i--) std::swap(queue[i], queue[esp_random() % (i + 1)]);
    }
    while (!queue.empty()) {
      String p = queue.back();
      queue.pop_back();
      if (exists(p) && decode(p)) return haveFrame = true;
    }
  }
  return haveFrame = false;
}

bool draw(Canvas& cv) {
  if (!haveFrame || !frame) return false;
  int ox = (Canvas::W - frameW) / 2, oy = (Canvas::H - frameH) / 2;
  uint16_t* px = cv.pixels();
  for (int y = 0; y < frameH; y++) memcpy(px + (oy + y) * Canvas::W + ox, frame + y * frameW, frameW * 2);
  return true;
}
}  // namespace photos
