// Layouts follow Pultwerk01's slides (desk_display.py: slide_clock,
// slide_weather, slide_forecast, slide_aqi, slide_uv, slide_wind, slide_sun):
// same positions, font sizes, wording and arcs.
#include "screens.h"

#include <Arduino.h>

#include "data.h"
#include "display.h"
#include "fonts_inter.h"

namespace screens {
namespace {
const char* kDaysLong[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
const char* kDaysShort[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* kMonths[] = {"JANUARY", "FEBRUARY", "MARCH",     "APRIL",   "MAY",      "JUNE",
                         "JULY",    "AUGUST",   "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

Canvas& cv() { return display::canvas(); }
const Theme& th() { return display::theme(); }

// --- icons, outlines 1.6 px like Pultwerk01's Canvas.sun / moon / cloud
void sunIcon(float cx, float cy, float r, float a0 = 0, float a1 = 360) {
  const Theme& t = th();
  cv().arc(cx, cy, r, a0, a1, 1.6f, t.fg);
  for (int i = 0; i < 8; i++) {
    if (i * 45 < a0 || i * 45 > a1) continue;
    float a = i * 45 * DEG_TO_RAD;
    cv().line(cx + cosf(a) * r * 1.5f, cy + sinf(a) * r * 1.5f, cx + cosf(a) * r * 2.0f, cy + sinf(a) * r * 2.0f,
              1.6f, t.fg);
  }
}

void moonIcon(float cx, float cy, float r) {
  float o = 0.45f * r;
  cv().strokeSdf(cx - 1.3f * r, cy - 1.3f * r, cx + 1.3f * r, cy + 1.3f * r, 1.6f, th().fg, [&](float x, float y) {
    float d1 = Canvas::sdCircle(x, y, cx, cy, r);
    float d2 = Canvas::sdCircle(x, y, cx + o, cy - o * 0.6f, r * 0.85f);
    return max(d1, -d2);
  });
}

void cloudIcon(float cx, float cy, float w) {
  // Cloud cover hides what's behind it (the sun of "partly cloudy").
  auto sd = [&](float x, float y) {
    float d = Canvas::sdCircle(x, y, cx - 0.26f * w, cy + 0.02f * w, 0.17f * w);
    d = min(d, Canvas::sdCircle(x, y, cx - 0.02f * w, cy - 0.10f * w, 0.26f * w));
    d = min(d, Canvas::sdCircle(x, y, cx + 0.27f * w, cy + 0.04f * w, 0.15f * w));
    d = min(d, Canvas::sdBox(x, y, cx - 0.26f * w, cy + 0.02f * w, cx + 0.27f * w, cy + 0.19f * w));
    return d;
  };
  int x0 = cx - 0.6f * w, y0 = cy - 0.5f * w, x1 = cx + 0.6f * w, y1 = cy + 0.5f * w;
  cv().fillSdf(x0, y0, x1, y1, th().bg, sd);
  cv().strokeSdf(x0, y0, x1, y1, 1.6f, th().fg, sd);
}

// Pultwerk01's weather_icon, scaled: k = 1 is the 120 px icon of the weather screen.
void weatherIcon(int code, bool day, float cx, float cy, float k = 1) {
  const uint16_t fg = th().fg;
  float s = 62 * k;
  if (code == 0) {
    if (day) sunIcon(cx, cy, 15 * k);
    else moonIcon(cx, cy, 21 * k);
  } else if (code == 1 || code == 2) {
    if (day) sunIcon(cx - 14 * k, cy - 12 * k, 11 * k, 170, 320);
    else moonIcon(cx - 14 * k, cy - 10 * k, 14 * k);
    cloudIcon(cx + 6 * k, cy + 6 * k, s * 0.9f);
  } else if (code == 45 || code == 48) {
    const float ws[] = {46, 36, 46};
    for (int i = 0; i < 3; i++)
      cv().line(cx - ws[i] * k / 2, cy + (-14 + i * 14) * k, cx + ws[i] * k / 2, cy + (-14 + i * 14) * k, 1.6f, fg);
  } else {
    cloudIcon(cx, cy - 6 * k, s);
    bool rain = (code >= 51 && code <= 67) || (code >= 80 && code <= 82);
    bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
    if (rain)
      for (int dx : {-14, 0, 14})
        cv().line(cx + (dx + 3) * k, cy + 16 * k, cx + (dx - 3) * k, cy + 28 * k, 1.6f, fg);
    else if (snow)
      for (int dx : {-14, 0, 14}) cv().disc(cx + dx * k, cy + 23 * k, 1.8f * k, fg);
    else if (code >= 95) {
      cv().line(cx + 3 * k, cy + 13 * k, cx - 5 * k, cy + 24 * k, 1.6f, fg);
      cv().line(cx - 5 * k, cy + 24 * k, cx + 2 * k, cy + 24 * k, 1.6f, fg);
      cv().line(cx + 2 * k, cy + 24 * k, cx - 4 * k, cy + 35 * k, 1.6f, fg);
    }
  }
}

const char* weatherWord(int code) {
  if (code == 0) return "CLEAR";
  if (code == 1 || code == 2) return "PARTLY CLOUDY";
  if (code == 3) return "OVERCAST";
  if (code == 45 || code == 48) return "FOG";
  if (code >= 51 && code <= 57) return "DRIZZLE";
  if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return "RAIN";
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "SNOW";
  if (code >= 95) return "THUNDERSTORM";
  return "";
}

const char* uvWord(float v) {
  if (v < 3) return "LOW";
  if (v < 6) return "MODERATE";
  if (v < 8) return "HIGH";
  if (v < 11) return "VERY HIGH";
  return "EXTREME";
}

const char* aqiWord(float v) {
  if (v <= 20) return "GOOD";
  if (v <= 40) return "FAIR";
  if (v <= 60) return "MODERATE";
  if (v <= 80) return "POOR";
  if (v <= 100) return "VERY POOR";
  return "EXTREMELY POOR";
}

const char* compass(float deg) {
  static const char* k[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return k[(int)((deg + 22.5f) / 45) % 8];
}

void ringMeter(float frac) {
  cv().arc(180, 180, 167, 0, 360, 1, th().faint);
  cv().arc(180, 180, 167, -90, -90 + 360 * constrain(frac, 0.0f, 1.0f), 1.6f, th().fg);
}

void placeholder(const char* what) {
  cv().text(180, 172, what, kLight15, th().dim, Canvas::Centre, 5);
  cv().text(180, 198, "WAITING FOR DATA", kLight13, th().faint, Canvas::Centre, 3);
}

int r(float v) { return (int)lroundf(v); }

// --- screens
void clockFace(const struct tm& t, bool synced, bool secondsDot) {
  const Theme& c = th();
  char hm[8];
  if (synced) snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
  else strcpy(hm, "--:--");
  cv().text(180, 165, hm, kThin124, c.fg);
  if (synced) {
    char d[24];
    snprintf(d, sizeof(d), "%d %s", t.tm_mday, kMonths[t.tm_mon]);
    cv().text(180, 246, kDaysLong[t.tm_wday], kLight15, c.dim, Canvas::Centre, 5);
    cv().text(180, 270, d, kLight15, c.dim, Canvas::Centre, 5);
  } else {
    cv().text(180, 258, "SETTING THE TIME", kLight15, c.dim, Canvas::Centre, 5);
  }
  if (secondsDot && synced) {
    float a = (t.tm_sec / 60.0f * 360 - 90) * DEG_TO_RAD;
    cv().disc(180 + cosf(a) * 167, 180 + sinf(a) * 167, 2.2f, c.fg);
  }
}

void weatherNow() {
  data::Weather w = data::weather();
  if (!w.ok) return placeholder("WEATHER");
  const Theme& c = th();
  weatherIcon(w.code, w.isDay, 180, 88);
  char b[24];
  snprintf(b, sizeof(b), "%d°", r(w.temp));
  cv().text(180, 188, b, kThin112, c.fg);
  cv().text(180, 252, weatherWord(w.code), kLight15, c.dim, Canvas::Centre, 5);
  snprintf(b, sizeof(b), "H %d°     L %d°", r(w.hi), r(w.lo));
  cv().text(180, 284, b, kLight15, c.dim);
}

void forecast() {
  data::Weather w = data::weather();
  if (!w.ok || !w.days) return placeholder("FORECAST");
  const Theme& c = th();
  const int ys[] = {112, 180, 248};
  for (int i = 0; i < w.days; i++) {
    const data::Day& d = w.forecast[i];
    int y = ys[i];
    cv().text(78, y, kDaysShort[d.wday], kLight15, c.dim, Canvas::Left, 4);
    weatherIcon(d.code, true, 160, y, 46.0f / 120);
    char b[12];
    snprintf(b, sizeof(b), "%d°", r(d.hi));
    cv().text(250, y, b, kThin38, c.fg, Canvas::Right);
    snprintf(b, sizeof(b), "%d°", r(d.lo));
    cv().text(258, y + 3, b, kLight15, c.dim, Canvas::Left);
  }
}

void airQuality() {
  data::Air a = data::air();
  if (!a.ok) return placeholder("AIR QUALITY");
  const Theme& c = th();
  char b[40];
  cv().text(180, 86, "AIR QUALITY", kLight15, c.dim, Canvas::Centre, 6);
  snprintf(b, sizeof(b), "%d", r(a.aqi));
  cv().text(180, 168, b, kThin112, c.fg);
  cv().text(180, 240, aqiWord(a.aqi), kLight15, c.dim, Canvas::Centre, 5);
  snprintf(b, sizeof(b), "PM2.5  %d     PM10  %d", r(a.pm25), r(a.pm10));
  cv().text(180, 282, b, kLight13, c.dim);
  ringMeter(a.aqi / 100);
}

void uvIndex() {
  data::Weather w = data::weather();
  if (!w.ok) return placeholder("UV INDEX");
  const Theme& c = th();
  char b[24];
  cv().text(180, 86, "UV INDEX", kLight15, c.dim, Canvas::Centre, 6);
  snprintf(b, sizeof(b), "%d", r(w.uv));
  cv().text(180, 168, b, kThin112, c.fg);
  cv().text(180, 240, uvWord(w.uv), kLight15, c.dim, Canvas::Centre, 5);
  snprintf(b, sizeof(b), "PEAK TODAY %d", r(w.uvMax));
  cv().text(180, 282, b, kLight13, c.faint, Canvas::Centre, 3);
  ringMeter(w.uv / 11);
}

void wind() {
  data::Weather w = data::weather();
  if (!w.ok) return placeholder("WIND");
  const Theme& c = th();
  char b[32];
  cv().text(180, 86, "WIND", kLight15, c.dim, Canvas::Centre, 6);
  snprintf(b, sizeof(b), "%d", r(w.wind));
  cv().text(180, 160, b, kThin112, c.fg);
  snprintf(b, sizeof(b), "KM/H  ·  %s", compass(w.windDir));
  cv().text(180, 222, b, kLight15, c.dim, Canvas::Centre, 4);
  float a = (w.windDir + 180 - 90) * DEG_TO_RAD;  // the dot sits where the wind is going
  cv().disc(180 + cosf(a) * 167, 180 + sinf(a) * 167, 3, c.fg);
  snprintf(b, sizeof(b), "HUMIDITY %d%%", r(w.humidity));
  cv().text(180, 276, b, kLight15, c.dim, Canvas::Centre, 3);
}

void sun(time_t now) {
  data::Weather w = data::weather();
  if (!w.ok || !w.sunrise[0]) return placeholder("SUN");
  const Theme& c = th();
  time_t rise = w.sunrise[0], set = w.sunset[0];
  if (now >= set && w.sunrise[1]) rise = w.sunrise[1];  // after sunset: the next sunrise
  bool day = now >= w.sunrise[0] && now < w.sunset[0];
  cv().arc(180, 180, 167, 180, 360, 1, c.faint);  // the day, horizon to horizon
  if (day) {
    float frac = (float)(now - w.sunrise[0]) / (w.sunset[0] - w.sunrise[0]);
    cv().arc(180, 180, 167, 180, 180 + 180 * frac, 1.6f, c.fg);
    float a = (180 + 180 * frac) * DEG_TO_RAD;
    cv().disc(180 + cosf(a) * 167, 180 + sinf(a) * 167, 9, c.bg);
    sunIcon(180 + cosf(a) * 167, 180 + sinf(a) * 167, 7);
  } else {
    moonIcon(180, 70, 14);
  }
  time_t shown = day ? set : rise;
  struct tm st;
  localtime_r(&shown, &st);
  char b[48];
  cv().text(180, 150, day ? "SUNSET" : "SUNRISE", kLight15, c.dim, Canvas::Centre, 5);
  snprintf(b, sizeof(b), "%02d:%02d", st.tm_hour, st.tm_min);
  cv().text(180, 196, b, kThin84, c.fg);
  long left = (long)(shown - now);
  snprintf(b, sizeof(b), "%ldH %02ldM %s", left / 3600, left % 3600 / 60, day ? "OF DAYLIGHT LEFT" : "TO SUNRISE");
  cv().text(180, 258, b, kLight13, c.dim, Canvas::Centre, 3);
  struct tm r0, s0;
  localtime_r(&w.sunrise[0], &r0);
  localtime_r(&w.sunset[0], &s0);
  snprintf(b, sizeof(b), "↑ %02d:%02d     ↓ %02d:%02d", r0.tm_hour, r0.tm_min, s0.tm_hour, s0.tm_min);
  cv().text(180, 290, b, kLight15, c.dim);
}
}  // namespace

bool hasData(Id id) {
  switch (id) {
    case Clock: return true;
    case Air: return data::air().ok;
    case Forecast: return data::weather().days > 0;
    default: return data::weather().ok;
  }
}

const char* name(Id id) {
  static const char* k[] = {"clock", "weather", "forecast", "air", "uv", "wind", "sun"};
  return id < kCount ? k[id] : "?";
}

void draw(Id id, const struct tm& now, bool synced) {
  cv().fill(th().bg);
  switch (id) {
    case Clock: clockFace(now, synced, true); break;
    case Weather: weatherNow(); break;
    case Forecast: forecast(); break;
    case Air: airQuality(); break;
    case Uv: uvIndex(); break;
    case Wind: wind(); break;
    case Sun: sun(time(nullptr)); break;
    default: break;
  }
}

void nightClock(const struct tm& now, bool synced) {
  cv().fill(th().bg);
  clockFace(now, synced, false);  // no moving dot at night
}

void nightDetail(const struct tm& now, bool synced) {
  const Theme& c = th();
  cv().fill(c.bg);
  char hm[8];
  if (synced) snprintf(hm, sizeof(hm), "%02d:%02d", now.tm_hour, now.tm_min);
  else strcpy(hm, "--:--");
  cv().text(180, 140, hm, kThin124, c.fg);
  data::Weather w = data::weather();
  if (w.ok && w.days) {
    char b[48];
    snprintf(b, sizeof(b), "TOMORROW  %d° / %d°", r(w.forecast[0].hi), r(w.forecast[0].lo));
    cv().text(180, 232, b, kLight15, c.dim, Canvas::Centre, 3);
    cv().text(180, 256, weatherWord(w.forecast[0].code), kLight13, c.dim, Canvas::Centre, 4);
  }
  cv().text(180, 292, "NO ALARM SET", kLight13, c.faint, Canvas::Centre, 4);  // alarms: v0.7
}

void pauseMark() {
  const uint16_t c = th().dim;
  cv().line(174, 322, 174, 334, 2, c);
  cv().line(186, 322, 186, 334, 2, c);
}
}  // namespace screens
