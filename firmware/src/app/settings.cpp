#include "settings.h"

#include <Preferences.h>

namespace settings {
namespace {
ScreenCfg list[screens::kCount];
int count = 0;

void defaults() {
  count = 0;
  for (int i = 0; i < screens::kCount; i++) list[count++] = {(screens::Id)i, true, 20};
}

// Stored as bytes: per screen id, enabled, seconds (2 bytes).
void save() {
  uint8_t b[screens::kCount * 4];
  for (int i = 0; i < count; i++) {
    b[i * 4] = list[i].id;
    b[i * 4 + 1] = list[i].enabled;
    b[i * 4 + 2] = list[i].seconds >> 8;
    b[i * 4 + 3] = list[i].seconds & 0xFF;
  }
  Preferences p;
  p.begin("screens", false);
  p.putBytes("list", b, count * 4);
  p.end();
}
}  // namespace

void begin() {
  defaults();
  Preferences p;
  p.begin("screens", true);
  uint8_t b[screens::kCount * 4];
  size_t n = p.getBytesLength("list");
  if (n && n <= sizeof(b) && n % 4 == 0) {
    p.getBytes("list", b, n);
    ScreenCfg in[screens::kCount];
    for (size_t i = 0; i < n / 4; i++)
      in[i] = {(screens::Id)b[i * 4], b[i * 4 + 1] != 0, (uint16_t)((b[i * 4 + 2] << 8) | b[i * 4 + 3])};
    p.end();
    setScreens(in, n / 4);  // validates, and adds screens new in this version
    return;
  }
  p.end();
}

int screenCount() { return count; }
const ScreenCfg& screen(int i) { return list[i]; }

int indexOf(screens::Id id) {
  for (int i = 0; i < count; i++)
    if (list[i].id == id) return i;
  return -1;
}

void setScreens(const ScreenCfg* in, int n) {
  bool seen[screens::kCount] = {};
  ScreenCfg out[screens::kCount];
  int m = 0;
  for (int i = 0; i < n && m < screens::kCount; i++) {
    int id = in[i].id;
    if (id < 0 || id >= screens::kCount || seen[id]) continue;
    seen[id] = true;
    out[m++] = {in[i].id, in[i].enabled || in[i].id == screens::Clock,
                (uint16_t)constrain((int)in[i].seconds, 3, 600)};
  }
  for (int id = 0; id < screens::kCount; id++)
    if (!seen[id]) out[m++] = {(screens::Id)id, id == screens::Clock, 20};
  memcpy(list, out, sizeof(out));
  count = m;
  save();
}
}  // namespace settings
