#include "canvas.h"

uint32_t Canvas::nextCp(const char*& s) {
  uint8_t c = *s++;
  if (c < 0x80) return c;
  int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t cp = c & (0x3F >> n);
  while (n-- && (*s & 0xC0) == 0x80) cp = (cp << 6) | (*s++ & 0x3F);
  return cp;
}

const Glyph* Canvas::find(const Font& f, uint32_t cp) {
  int lo = 0, hi = f.count - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (f.glyphs[mid].cp == cp) return &f.glyphs[mid];
    if (f.glyphs[mid].cp < cp) lo = mid + 1;
    else hi = mid - 1;
  }
  return nullptr;
}

int Canvas::capHeight(const Font& f) {
  // Digits are in every font; the middle of a '0' is the visual middle.
  const Glyph* g = find(f, '0');
  return g ? -g->y : f.ascent * 7 / 10;
}

int Canvas::textWidth(const char* s, const Font& f, int track) {
  int w = 0, n = 0;
  while (*s) {
    uint32_t cp = nextCp(s);
    const Glyph* g = find(f, cp);
    if (!g && cp >= 'a' && cp <= 'z') g = find(f, cp - 32);  // small fonts are capitals only
    if (g) {
      w += g->adv;
      n++;
    }
  }
  return w + (n > 1 ? (n - 1) * track : 0);
}

int Canvas::text(int x, int y, const char* s, const Font& f, uint16_t c, Align al, int track) {
  int w = textWidth(s, f, track);
  int pen = al == Centre ? x - w / 2 : al == Right ? x - w : x;
  int base = y + capHeight(f) / 2;
  while (*s) {
    uint32_t cp = nextCp(s);
    const Glyph* g = find(f, cp);
    if (!g && cp >= 'a' && cp <= 'z') g = find(f, cp - 32);
    if (!g) continue;
    const uint8_t* bits = f.bits + g->off;
    int rowb = (g->w + 1) / 2;
    for (int r = 0; r < g->h; r++) {
      for (int k = 0; k < g->w; k++) {
        uint8_t b = bits[r * rowb + k / 2];
        int v = (k & 1) ? (b & 15) : (b >> 4);
        if (v) blend(pen + g->x + k, base + g->y + r, c, v * 17);
      }
    }
    pen += g->adv + track;
  }
  return w;
}
