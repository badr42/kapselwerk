// Minimal SSD1306 128 x 32 driver for bring-up: a 512-byte frame buffer and
// the 5 x 7 font at scale 1 or 2. No library, so the bench build needs no
// downloads.
#pragma once
#include <Arduino.h>
#include <Wire.h>

#include "font5x7.h"

class Oled {
 public:
  static constexpr int W = 128, H = 32;

  bool begin(uint8_t addr) {
    addr_ = addr;
    static const uint8_t init[] = {
        0xAE,        // display off
        0xD5, 0x80,  // clock
        0xA8, 0x1F,  // multiplex 32
        0xD3, 0x00,  // offset
        0x40,        // start line 0
        0x8D, 0x14,  // charge pump on (3.3 V module)
        0x20, 0x00,  // horizontal addressing
        0xA1,        // segment remap
        0xC8,        // COM scan descending
        0xDA, 0x02,  // COM pins for 128 x 32
        0x81, 0x8F,  // contrast
        0xD9, 0xF1,  // pre-charge
        0xDB, 0x40,  // VCOMH
        0xA4,        // follow RAM
        0xA6,        // normal (not inverted)
        0x2E,        // no scroll
        0xAF,        // display on
    };
    for (uint8_t c : init) {
      if (!cmd(c)) return false;
    }
    clear();
    show();
    return true;
  }

  void clear() { memset(buf_, 0, sizeof(buf_)); }

  void pixel(int x, int y, bool on = true) {
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    uint8_t& b = buf_[(y / 8) * W + x];
    if (on) b |= 1 << (y & 7);
    else b &= ~(1 << (y & 7));
  }

  void rect(int x, int y, int w, int h, bool fill = false) {
    for (int i = 0; i < w; i++) {
      for (int j = 0; j < h; j++) {
        if (fill || i == 0 || j == 0 || i == w - 1 || j == h - 1) pixel(x + i, y + j);
      }
    }
  }

  // Draws text at (x, y), scale 1 (6 px per char) or more. Returns the end x.
  int text(int x, int y, const char* s, int scale = 1) {
    for (; *s; s++) {
      const uint8_t* g = fontGlyph(*s);
      for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
          if (g[col] & (1 << row)) {
            for (int dx = 0; dx < scale; dx++)
              for (int dy = 0; dy < scale; dy++) pixel(x + col * scale + dx, y + row * scale + dy);
          }
        }
      }
      x += 6 * scale;
    }
    return x;
  }

  bool show() {
    if (!cmd(0x21) || !cmd(0) || !cmd(W - 1)) return false;  // columns
    if (!cmd(0x22) || !cmd(0) || !cmd(H / 8 - 1)) return false;  // pages
    for (int i = 0; i < (int)sizeof(buf_); i += 16) {
      Wire.beginTransmission(addr_);
      Wire.write(0x40);
      Wire.write(buf_ + i, 16);
      if (Wire.endTransmission() != 0) return false;
    }
    return true;
  }

  bool contrast(uint8_t c) { return cmd(0x81) && cmd(c); }
  bool power(bool on) { return cmd(on ? 0xAF : 0xAE); }
  // Every pixel on regardless of RAM (0xA5), or back to RAM (0xA4).
  bool allOn(bool on) { return cmd(on ? 0xA5 : 0xA4); }

 private:
  bool cmd(uint8_t c) {
    Wire.beginTransmission(addr_);
    Wire.write(0x00);
    Wire.write(c);
    return Wire.endTransmission() == 0;
  }

  uint8_t addr_ = 0x3C;
  uint8_t buf_[W * H / 8];
};
