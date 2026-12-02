// A 360 x 360 RGB565 frame in PSRAM, drawn off-screen and pushed whole to the
// round screen (brief §7). Text uses the anti-aliased Inter fonts; shapes are
// signed distance functions, so every edge is smooth and the weather icons
// can be built from circles and boxes the way Pultwerk01 builds them.
#pragma once
#include <Arduino.h>
#include <math.h>

#include "font_types.h"

class Canvas {
 public:
  static constexpr int W = 360, H = 360;

  bool begin() {
    px_ = (uint16_t*)ps_malloc(W * H * 2);
    return px_ != nullptr;
  }
  uint16_t* pixels() { return px_; }

  static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  void fill(uint16_t c) {
    for (int i = 0; i < W * H; i++) px_[i] = c;
  }

  // Mixes colour c into (x, y) with coverage a (0..255).
  inline void blend(int x, int y, uint16_t c, int a) {
    if ((unsigned)x >= W || (unsigned)y >= H || a <= 0) return;
    uint16_t& d = px_[y * W + x];
    if (a >= 255) {
      d = c;
      return;
    }
    int r = ((c >> 11) * a + (d >> 11) * (255 - a)) / 255;
    int g = (((c >> 5) & 63) * a + ((d >> 5) & 63) * (255 - a)) / 255;
    int b = ((c & 31) * a + (d & 31) * (255 - a)) / 255;
    d = (r << 11) | (g << 5) | b;
  }

  void fillRect(int x, int y, int w, int h, uint16_t c) {
    for (int j = max(0, y); j < min(H, y + h); j++)
      for (int i = max(0, x); i < min(W, x + w); i++) px_[j * W + i] = c;
  }

  // --- shapes: sd(x, y) is the signed distance to the shape's edge (negative inside)
  template <typename F>
  void fillSdf(int x0, int y0, int x1, int y1, uint16_t c, F sd) {
    for (int y = max(0, y0); y <= min(H - 1, y1); y++)
      for (int x = max(0, x0); x <= min(W - 1, x1); x++) {
        float cov = 0.5f - sd(x + 0.5f, y + 0.5f);
        if (cov > 0) blend(x, y, c, cov >= 1 ? 255 : (int)(cov * 255));
      }
  }
  // An outline lw px wide along the shape's edge.
  template <typename F>
  void strokeSdf(int x0, int y0, int x1, int y1, float lw, uint16_t c, F sd) {
    fillSdf(x0, y0, x1, y1, c, [&](float x, float y) { return fabsf(sd(x, y)) - lw * 0.5f; });
  }

  static float sdCircle(float x, float y, float cx, float cy, float r) {
    return hypotf(x - cx, y - cy) - r;
  }
  static float sdBox(float x, float y, float x0, float y0, float x1, float y1) {
    float dx = max(x0 - x, x - x1), dy = max(y0 - y, y - y1);
    float ox = max(dx, 0.0f), oy = max(dy, 0.0f);
    return hypotf(ox, oy) + min(max(dx, dy), 0.0f);
  }
  static float sdSegment(float x, float y, float ax, float ay, float bx, float by) {
    float px = x - ax, py = y - ay, vx = bx - ax, vy = by - ay;
    float t = constrain((px * vx + py * vy) / (vx * vx + vy * vy + 1e-6f), 0.0f, 1.0f);
    return hypotf(px - vx * t, py - vy * t);
  }

  void disc(float cx, float cy, float r, uint16_t c) {
    fillSdf(cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1, c,
            [&](float x, float y) { return sdCircle(x, y, cx, cy, r); });
  }
  void line(float ax, float ay, float bx, float by, float lw, uint16_t c) {
    fillSdf(min(ax, bx) - lw, min(ay, by) - lw, max(ax, bx) + lw, max(ay, by) + lw, c,
            [&](float x, float y) { return sdSegment(x, y, ax, ay, bx, by) - lw * 0.5f; });
  }
  // Arc from degree a0 to a1, clockwise, 0 = 3 o'clock (Pillow's convention, as Pultwerk01).
  void arc(float cx, float cy, float r, float a0, float a1, float lw, uint16_t c) {
    float s0 = a0 * DEG_TO_RAD, span = (a1 - a0) * DEG_TO_RAD;
    if (span <= 0) return;
    bool full = span >= TWO_PI - 1e-3f;
    fillSdf(cx - r - lw, cy - r - lw, cx + r + lw, cy + r + lw, c, [&](float x, float y) {
      float d = fabsf(hypotf(x - cx, y - cy) - r) - lw * 0.5f;
      if (full) return d;
      float a = atan2f(y - cy, x - cx) - s0;
      while (a < 0) a += TWO_PI;
      while (a >= TWO_PI) a -= TWO_PI;
      if (a <= span) return d;
      // outside the angle: distance to the nearer end cap
      float e0x = cx + cosf(s0) * r, e0y = cy + sinf(s0) * r;
      float e1x = cx + cosf(s0 + span) * r, e1y = cy + sinf(s0 + span) * r;
      return min(hypotf(x - e0x, y - e0y), hypotf(x - e1x, y - e1y)) - lw * 0.5f;
    });
  }

  // A filled triangle with smooth edges (signed distance to its three edges).
  void triangle(float ax, float ay, float bx, float by, float cx, float cy, uint16_t c) {
    float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
    if (fabsf(area) < 1e-3f) return;
    float s = area > 0 ? 1 : -1;  // orient the edges so inside is negative
    auto edge = [&](float x, float y, float x0, float y0, float x1, float y1) {
      float ex = x1 - x0, ey = y1 - y0, len = hypotf(ex, ey);
      return -s * (ex * (y - y0) - ey * (x - x0)) / len;
    };
    fillSdf(min(ax, min(bx, cx)) - 1, min(ay, min(by, cy)) - 1, max(ax, max(bx, cx)) + 1, max(ay, max(by, cy)) + 1, c,
            [&](float x, float y) {
              return max(edge(x, y, ax, ay, bx, by), max(edge(x, y, bx, by, cx, cy), edge(x, y, cx, cy, ax, ay)));
            });
  }

  // --- text
  enum Align { Left, Centre, Right };
  // Draws s (UTF-8) with its capitals' vertical middle at y, like Pultwerk01's
  // "mm" anchor; track adds pixels between letters. Returns the width.
  int text(int x, int y, const char* s, const Font& f, uint16_t c, Align al = Centre, int track = 0);
  int textWidth(const char* s, const Font& f, int track = 0);

 private:
  static const Glyph* find(const Font& f, uint32_t cp);
  static uint32_t nextCp(const char*& s);
  static int capHeight(const Font& f);
  uint16_t* px_ = nullptr;
};
