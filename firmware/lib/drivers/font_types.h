// Anti-aliased bitmap fonts (see tools/make_fonts.py).
#pragma once
#include <stdint.h>

struct Glyph {
  uint32_t cp;    // Unicode code point
  uint32_t off;   // into the font's bits
  uint8_t w, h;   // ink box
  int16_t x, y;   // ink box offset from the pen position on the baseline
  uint8_t adv;    // pen advance
};

struct Font {
  const uint8_t* bits;  // 4-bit coverage, two pixels per byte, rows padded to bytes
  const Glyph* glyphs;  // sorted by cp
  uint16_t count;
  uint8_t ascent, descent;
};
