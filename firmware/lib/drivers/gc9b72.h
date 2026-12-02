// GC9B72 (360 x 360 round IPS) over 4-wire SPI, for bring-up.
//
// Init sequence: the one Pultwerk01 runs, from the Python `gc9b72` 0.1.0
// package, which took it from xboot's fb-gc9b72.c. Pixels are RGB565,
// big-endian on the wire. Rotation is MADCTL; the bench decides which of the
// four the capsule needs (screen mounted 90 deg, pin tab to the right).
#pragma once
#include <Arduino.h>
#include <SPI.h>

class Gc9b72 {
 public:
  static constexpr int W = 360, H = 360;

  void begin(int sck, int mosi, int cs, int dc, int rst, uint32_t hz) {
    cs_ = cs;
    dc_ = dc;
    rst_ = rst;
    hz_ = hz;
    pinMode(cs_, OUTPUT);
    digitalWrite(cs_, HIGH);
    pinMode(dc_, OUTPUT);
    digitalWrite(dc_, LOW);
    pinMode(rst_, OUTPUT);
    digitalWrite(rst_, HIGH);
    spi_.begin(sck, -1, mosi, -1);
    reset();
    init();
  }

  void setSpeed(uint32_t hz) { hz_ = hz; }
  uint32_t speed() const { return hz_; }

  void reset() {
    digitalWrite(rst_, HIGH);
    delay(50);
    digitalWrite(rst_, LOW);
    delay(50);
    digitalWrite(rst_, HIGH);
    delay(150);
  }

  void init() {
    struct Cmd {
      uint8_t c;
      uint8_t n;
      uint8_t d[32];
    };
    static const Cmd seq[] = {
        {0xFE, 0, {}},
        {0xEF, 0, {}},
        {0x80, 1, {0x19}},
        {0x82, 1, {0x09}},
        {0x83, 1, {0x03}},
        {0x88, 1, {0x00}},
        {0x89, 1, {0x38}},
        {0x8A, 1, {0x40}},
        {0x8B, 1, {0x0A}},
        {0x8C, 1, {0x00}},
        {0x81, 1, {0xFF}},
        {0x84, 1, {0xFF}},
        {0x85, 1, {0xFF}},
        {0x86, 1, {0xFF}},
        {0x87, 1, {0xFF}},
        {0x8E, 1, {0xFF}},
        {0x8F, 1, {0xFF}},
        {0x98, 1, {0x3E}},
        {0x99, 1, {0x3E}},
        {0x7D, 1, {0x72}},
        {0x70, 10, {0x02, 0x03, 0x03, 0x06, 0x03, 0x03, 0x09, 0x07, 0x09, 0x03}},
        {0x90, 4, {0x06, 0x06, 0x01, 0x01}},
        {0x93, 3, {0x02, 0xFF, 0x00}},
        {0xCB, 1, {0x02}},
        {0xFB, 2, {0x00, 0x00}},
        {0xF6, 1, {0xC0}},
        {0x6C, 7, {0x00, 0x00, 0x22, 0x00, 0xCC, 0x04, 0x58}},
        {0xAA, 2, {0x0B, 0x00}},
        {0xEC, 1, {0x07}},
        {0xF9, 1, {0x40}},
        {0xEB, 2, {0x01, 0x67}},
        {0x74, 6, {0x01, 0x60, 0x00, 0x00, 0x00, 0x00}},
        {0xB5, 3, {0x14, 0x14, 0x14}},
        {0x6E, 32, {0x0B, 0x0B, 0x09, 0x09, 0x13, 0x13, 0x11, 0x11, 0x16, 0x15, 0x01,
                    0x04, 0x00, 0x0D, 0x1D, 0x00, 0x00, 0x1D, 0x0D, 0x00, 0x04, 0x08,
                    0x15, 0x16, 0x12, 0x12, 0x14, 0x14, 0x0A, 0x0A, 0x0C, 0x0C}},
        {0x60, 4, {0x38, 0x1C, 0x13, 0x56}},
        {0x61, 4, {0xF8, 0x0A, 0x13, 0x56}},
        {0x62, 4, {0xF8, 0x0B, 0x13, 0x56}},
        {0x63, 4, {0x38, 0x1C, 0x13, 0x56}},
        {0x64, 6, {0x38, 0x20, 0x72, 0xF8, 0x13, 0x56}},
        {0x65, 6, {0x78, 0x1A, 0x70, 0x0B, 0x56, 0x13}},
        {0x66, 6, {0x38, 0x24, 0x72, 0xFC, 0x13, 0x56}},
        {0x68, 7, {0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}},
        {0x69, 7, {0xB3, 0x08, 0x0E, 0x08, 0x0E, 0x0A, 0x0A}},
        {0x6A, 2, {0x00, 0x00}},
        {0x3A, 1, {0x05}},  // COLMOD: 16 bpp RGB565
        {0x36, 1, {0x00}},  // MADCTL
        {0x7C, 2, {0xB6, 0x29}},
        {0xAC, 1, {0x40}},
        {0xC3, 1, {0x1A}},
        {0xC4, 1, {0x24}},
        {0xC9, 1, {0x2F}},
        {0xF0, 6, {0x11, 0x17, 0x08, 0x06, 0x05, 0x38}},  // gamma
        {0xF1, 6, {0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}},
        {0xF2, 6, {0x11, 0x17, 0x08, 0x06, 0x05, 0x38}},
        {0xF3, 6, {0x4D, 0x72, 0x72, 0x2D, 0x34, 0x8F}},
        {0xB4, 1, {0x0A}},
        {0x35, 1, {0x00}},  // tearing effect line on
        {0xFE, 0, {}},
        {0xEE, 0, {}},
    };
    for (const Cmd& c : seq) command(c.c, c.d, c.n);
    applyMadctl();
    command(invert_ ? 0x21 : 0x20);
    command(0x11);  // sleep out
    delay(120);
    command(0x29);  // display on
    delay(20);
  }

  // rotation 0..3 = 0, 90, 180, 270 degrees (same table as the Python driver)
  void setRotation(int r) {
    rotation_ = r & 3;
    applyMadctl();
  }
  int rotation() const { return rotation_; }
  void setBgr(bool bgr) {
    bgr_ = bgr;
    applyMadctl();
  }
  bool bgr() const { return bgr_; }
  void setInvert(bool inv) {
    invert_ = inv;
    command(inv ? 0x21 : 0x20);
  }
  bool invert() const { return invert_; }

  static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  void fillRect(int x, int y, int w, int h, uint16_t color) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w <= 0 || h <= 0) return;
    static uint8_t line[W * 2];
    for (int i = 0; i < w; i++) {
      line[2 * i] = color >> 8;
      line[2 * i + 1] = color & 0xFF;
    }
    begin_();
    window(x, y, w, h);
    digitalWrite(dc_, HIGH);
    for (int j = 0; j < h; j++) spi_.writeBytes(line, w * 2);
    end_();
  }

  void fill(uint16_t color) { fillRect(0, 0, W, H, color); }

  // Filled disc, drawn as one span per row.
  void fillCircle(int cx, int cy, int r, uint16_t color) {
    for (int dy = -r; dy <= r; dy++) {
      int dx = (int)sqrtf((float)(r * r - dy * dy));
      fillRect(cx - dx, cy + dy, 2 * dx + 1, 1, color);
    }
  }

  // 5 x 7 text, each font pixel a scale x scale block. Returns the end x.
  int text(int x, int y, const char* s, int scale, uint16_t fg);

  // Pushes a whole frame (big-endian RGB565, W*H*2 bytes), e.g. from PSRAM.
  void pushFrame(const uint8_t* frame) {
    begin_();
    window(0, 0, W, H);
    digitalWrite(dc_, HIGH);
    const int chunk = 4092;
    for (int i = 0; i < W * H * 2; i += chunk) {
      int n = min(chunk, W * H * 2 - i);
      spi_.writeBytes(frame + i, n);
    }
    end_();
  }

  // Pushes a whole frame of native-endian RGB565 (a Canvas), swapping bytes
  // for the wire one line at a time.
  void pushNative(const uint16_t* px) {
    static uint8_t line[W * 2];
    begin_();
    window(0, 0, W, H);
    digitalWrite(dc_, HIGH);
    for (int y = 0; y < H; y++) {
      const uint16_t* row = px + y * W;
      for (int x = 0; x < W; x++) {
        line[2 * x] = row[x] >> 8;
        line[2 * x + 1] = row[x] & 0xFF;
      }
      spi_.writeBytes(line, W * 2);
    }
    end_();
  }

 private:
  void applyMadctl() {
    static const uint8_t rot[4] = {0x00, 0x20 | 0x40, 0x40 | 0x80, 0x20 | 0x80};
    uint8_t m = rot[rotation_] | (bgr_ ? 0x08 : 0x00);
    command(0x36, &m, 1);
  }

  void command(uint8_t c, const uint8_t* d = nullptr, uint8_t n = 0) {
    begin_();
    digitalWrite(dc_, LOW);
    spi_.write(c);
    if (n) {
      digitalWrite(dc_, HIGH);
      spi_.writeBytes(d, n);
    }
    end_();
  }

  void window(int x, int y, int w, int h) {
    int x1 = x + w - 1, y1 = y + h - 1;
    uint8_t ca[4] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t ra[4] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
    digitalWrite(dc_, LOW);
    spi_.write(0x2A);
    digitalWrite(dc_, HIGH);
    spi_.writeBytes(ca, 4);
    digitalWrite(dc_, LOW);
    spi_.write(0x2B);
    digitalWrite(dc_, HIGH);
    spi_.writeBytes(ra, 4);
    digitalWrite(dc_, LOW);
    spi_.write(0x2C);
  }

  void begin_() {
    spi_.beginTransaction(SPISettings(hz_, MSBFIRST, SPI_MODE0));
    digitalWrite(cs_, LOW);
  }
  void end_() {
    digitalWrite(cs_, HIGH);
    spi_.endTransaction();
  }

  SPIClass spi_{FSPI};
  int cs_ = -1, dc_ = -1, rst_ = -1;
  uint32_t hz_ = 40000000;
  int rotation_ = 0;
  bool bgr_ = false, invert_ = false;
};

#include "font5x7.h"

inline int Gc9b72::text(int x, int y, const char* s, int scale, uint16_t fg) {
  for (; *s; s++) {
    const uint8_t* g = fontGlyph(*s);
    for (int col = 0; col < 5; col++) {
      for (int row = 0; row < 7; row++) {
        if (g[col] & (1 << row)) fillRect(x + col * scale, y + row * scale, scale, scale, fg);
      }
    }
    x += 6 * scale;
  }
  return x;
}
