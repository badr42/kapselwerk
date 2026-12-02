// Layouts follow Pultwerk01's slides (desk_display.py: slide_clock,
// slide_weather, slide_forecast, slide_aqi, slide_uv, slide_wind, slide_sun,
// slide_prayer, slide_hijri, slide_moon, slide_calendar, slide_countdown,
// slide_price): same positions, font sizes, wording and arcs. Pultwerk01's
// Arabic lines (Hijri month in Arabic) wait for the Arabic font work (brief §7).
#include "screens.h"

#include <Arduino.h>

#include <algorithm>

#include "data.h"
#include "display.h"
#include "fonts_inter.h"
#include "alarm.h"
#include "photos.h"
#include "settings.h"

namespace screens {
namespace {
const char* kDaysLong[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
const char* kDaysShort[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* kMonths[] = {"JANUARY", "FEBRUARY", "MARCH",     "APRIL",   "MAY",      "JUNE",
                         "JULY",    "AUGUST",   "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

const char* kHijriMonths[] = {"MUHARRAM",      "SAFAR",             "RABI' AL-AWWAL", "RABI' AL-THANI",
                              "JUMADA AL-ULA", "JUMADA AL-AKHIRAH", "RAJAB",          "SHA'BAN",
                              "RAMADAN",       "SHAWWAL",           "DHU AL-QI'DAH",  "DHU AL-HIJJAH"};
int tickerIndex = 0;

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

// --- moon (Pultwerk01's moon_phase / moon_name / Canvas.moon_phase)
// 0 = new, 0.25 = first quarter, 0.5 = full, 0.75 = last quarter
float moonPhase(time_t utc) {
  const double ref = 947182440.0;  // 2000-01-06 18:14 UTC, a new moon
  double days = (utc - ref) / 86400.0;
  double p = fmod(days / 29.530588853, 1.0);
  return p < 0 ? p + 1 : p;
}

const char* moonName(float p) {
  static const char* k[] = {"NEW MOON",  "WAXING CRESCENT", "FIRST QUARTER", "WAXING GIBBOUS",
                            "FULL MOON", "WANING GIBBOUS",  "LAST QUARTER",  "WANING CRESCENT"};
  return k[(int)(p * 8 + 0.5f) % 8];
}

// A disc with the lit part and a correct terminator; waxing lights the right side.
void moonDisc(float cx, float cy, float r, float phase) {
  const uint16_t lit = Canvas::rgb(230, 230, 234), dark = Canvas::rgb(34, 34, 38), rim = Canvas::rgb(90, 90, 96);
  cv().disc(cx, cy, r, dark);
  float k = cosf(TWO_PI * phase);  // terminator half-width as a fraction of the radius
  bool waxing = phase < 0.5f;
  cv().fillSdf(cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1, lit, [&](float x, float y) {
    float u = (x - cx) / r, v = (y - cy) / r;
    float disc = Canvas::sdCircle(x, y, cx, cy, r);
    float half = sqrtf(max(0.0f, 1 - v * v));
    // waxing: lit where u > k*half; waning: lit where u < -k*half
    float edge = waxing ? (k * half - u) : (u + k * half);
    return max(disc, edge * r);
  });
  cv().arc(cx, cy, r, 0, 360, 1.2f, rim);
}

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
void prayerScreen(time_t now) {
  data::Prayer p = data::prayer();
  if (!p.ok) return placeholder("PRAYER");
  const Theme& c = th();
  // the next prayer after now, and the one before it (for the ring)
  time_t next = 0, prev = 0;
  int name = 0;
  for (int d = 0; d < 2 && !next; d++)
    for (int i = 0; i < data::kPrayers; i++)
      if (p.at[d][i] > now) {
        next = p.at[d][i];
        name = i;
        break;
      }
  if (!next) return placeholder("PRAYER");
  for (int d = 0; d < 2; d++)
    for (int i = 0; i < data::kPrayers; i++)
      if (p.at[d][i] <= now && p.at[d][i] > prev) prev = p.at[d][i];
  time_t start = prev ? prev : next - 6 * 3600;
  ringMeter((float)(now - start) / (float)max((long)(next - start), 1L));
  char b[24];
  String up = data::kPrayerNames[name];
  up.toUpperCase();
  cv().text(180, 104, up.c_str(), kLight15, c.dim, Canvas::Centre, 8);
  long secs = next - now, h = secs / 3600, m = secs % 3600 / 60;
  if (h) {
    snprintf(b, sizeof(b), "%ld:%02ld", h, m);
    cv().text(180, 182, b, kThin112, c.fg);
    cv().text(180, 248, "HOURS", kLight13, c.dim, Canvas::Centre, 5);
  } else {
    snprintf(b, sizeof(b), "%ld", max(m, 1L));
    cv().text(180, 182, b, kThin112, c.fg);
    cv().text(180, 248, "MINUTES", kLight13, c.dim, Canvas::Centre, 5);
  }
  struct tm t;
  localtime_r(&next, &t);
  snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  cv().text(180, 284, b, kLight15, c.dim);
}

void hijriScreen() {
  data::Prayer p = data::prayer();
  if (!p.ok || p.hMonth < 1 || p.hMonth > 12) return placeholder("HIJRI DATE");
  const Theme& c = th();
  char b[16];
  cv().text(180, 88, kHijriMonths[p.hMonth - 1], kLight15, c.dim, Canvas::Centre, 5);
  snprintf(b, sizeof(b), "%d", p.hDay);
  cv().text(180, 172, b, kThin124, c.fg);
  snprintf(b, sizeof(b), "%d AH", p.hYear);
  cv().text(180, 246, b, kLight15, c.dim, Canvas::Centre, 4);
  ringMeter(p.hDay / 30.0f);
}

void moonScreen(time_t now) {
  float p = moonPhase(now);
  float ill = (1 - cosf(TWO_PI * p)) / 2;
  moonDisc(180, 150, 72, p);
  cv().text(180, 262, moonName(p), kLight15, th().dim, Canvas::Centre, 5);
  char b[24];
  snprintf(b, sizeof(b), "%d%% ILLUMINATED", (int)lroundf(ill * 100));
  cv().text(180, 292, b, kLight13, th().dim, Canvas::Centre, 3);
}

void calendarScreen(const struct tm& now) {
  const Theme& c = th();
  cv().text(180, 66, kMonths[now.tm_mon], kLight15, c.dim, Canvas::Centre, 6);
  // first weekday of the month (Sunday first) and its length
  struct tm first = now;
  first.tm_mday = 1;
  first.tm_hour = 12;
  first.tm_isdst = -1;
  mktime(&first);
  struct tm last = first;
  last.tm_mon += 1;
  last.tm_mday = 0;  // day 0 of next month = last day of this one
  mktime(&last);
  int days = last.tm_mday, lead = first.tm_wday;
  int weeks = (lead + days + 6) / 7;
  const int cw = 33, x0 = 180 - 3 * cw, rh = weeks <= 5 ? 30 : 26;
  const char* hd[] = {"S", "M", "T", "W", "T", "F", "S"};
  for (int i = 0; i < 7; i++) cv().text(x0 + i * cw, 100, hd[i], kRegular11, i < 5 ? c.dim : c.faint);
  for (int d = 1; d <= days; d++) {
    int cell = lead + d - 1, col = cell % 7, row = cell / 7;
    int x = x0 + col * cw, y = 132 + row * rh;
    char b[4];
    snprintf(b, sizeof(b), "%d", d);
    if (d == now.tm_mday) {
      cv().disc(x, y, 12.5f, c.accent);
      cv().text(x, y, b, kLight15, c.fg);
    } else {
      cv().text(x, y, b, kLight15, col < 5 ? c.fg : c.dim);  // Friday and Saturday dimmed
    }
  }
}

bool countdownTarget(time_t& target) {
  settings::Countdown cd = settings::countdown();
  struct tm t = {};
  if (sscanf(cd.date, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday) != 3) return false;
  t.tm_year -= 1900;
  t.tm_mon -= 1;
  t.tm_hour = 12;
  t.tm_isdst = -1;
  target = mktime(&t);
  return target > 0;
}

void countdownScreen(const struct tm& now) {
  time_t target;
  if (!countdownTarget(target)) return placeholder("COUNTDOWN");
  const Theme& c = th();
  struct tm today = now;
  today.tm_hour = 12;
  today.tm_min = today.tm_sec = 0;
  today.tm_isdst = -1;
  long days = lround(difftime(target, mktime(&today)) / 86400.0);
  settings::Countdown cd = settings::countdown();
  cv().text(180, 92, cd.label, kLight15, c.dim, Canvas::Centre, 6);
  char b[32];
  snprintf(b, sizeof(b), "%ld", labs(days));
  cv().text(180, 178, b, kThin124, c.fg);
  cv().text(180, 262, days > 0 ? "DAYS TO GO" : days == 0 ? "TODAY" : "DAYS AGO", kLight15, c.dim, Canvas::Centre, 5);
  struct tm tt;
  localtime_r(&target, &tt);
  snprintf(b, sizeof(b), "%d %s %d", tt.tm_mday, kMonths[tt.tm_mon], tt.tm_year + 1900);
  cv().text(180, 292, b, kLight13, c.faint, Canvas::Centre, 3);
}

// 1234567.891 -> "1,234,567.89"
void money(char* out, size_t n, float v) {
  char raw[24];
  snprintf(raw, sizeof(raw), "%.2f", fabsf(v));
  char* dot = strchr(raw, '.');
  int intLen = dot - raw;
  size_t o = 0;
  if (v < 0 && o + 1 < n) out[o++] = '-';
  for (int i = 0; i < intLen && o + 1 < n; i++) {
    out[o++] = raw[i];
    int left = intLen - i - 1;
    if (left && left % 3 == 0 && o + 1 < n) out[o++] = ',';
  }
  for (char* p = dot; *p && o + 1 < n; p++) out[o++] = *p;
  out[o] = 0;
}

void priceScreen() {
  settings::Ticker t[settings::kMaxTickers];
  int n = settings::tickers(t);
  if (!n) return placeholder("PRICES");
  const settings::Ticker& tk = t[tickerIndex % n];
  const Theme& c = th();
  cv().text(180, 92, tk.label, kLight15, c.dim, Canvas::Centre, 6);
  data::Quote q = data::quote(tk.symbol);
  if (!q.ok) {
    cv().text(180, 180, "WAITING FOR DATA", kLight13, c.faint, Canvas::Centre, 3);
    return;
  }
  float chg = q.prev ? (q.price / q.prev - 1) * 100 : 0;
  const uint16_t up = Canvas::rgb(74, 214, 142), down = Canvas::rgb(255, 94, 94);
  uint16_t col = chg >= 0 ? up : down;
  char b[32];
  money(b, sizeof(b), q.price);
  // the largest size that fits 270 px, as Pultwerk01's fit_text
  const Font& f = cv().textWidth(b, kThin84) <= 270 ? kThin84 : cv().textWidth(b, kThin60) <= 270 ? kThin60 : kThin38;
  cv().text(180, 168, b, f, c.fg);
  snprintf(b, sizeof(b), "%s%.2f%%", chg >= 0 ? "+" : "−", fabsf(chg));
  cv().text(180, 230, b, kLight26, col);
  if (q.n > 3) {
    float lo = q.closes[0], hi = lo;
    for (int i = 0; i < q.n; i++) {
      lo = min(lo, q.closes[i]);
      hi = max(hi, q.closes[i]);
    }
    float span = (hi - lo) > 0 ? hi - lo : 1;
    for (int i = 1; i < q.n; i++) {
      float x0 = 85 + 190.0f * (i - 1) / (q.n - 1), x1 = 85 + 190.0f * i / (q.n - 1);
      float y0 = 296 - 34 * (q.closes[i - 1] - lo) / span, y1 = 296 - 34 * (q.closes[i] - lo) / span;
      cv().line(x0, y0, x1, y1, 1.3f, col);
    }
  }
}
}  // namespace

void setTicker(int index) { tickerIndex = index; }

void enter(Id id) {
  if (id == Photo) photos::next();
}

bool hasData(Id id) {
  switch (id) {
    case Clock: return true;
    case Prayer: return data::prayer().ok;
    case Hijri: return data::prayer().ok && data::prayer().hMonth > 0;
    case Moon:
    case Calendar: return true;
    case Countdown: {
      time_t t;
      return countdownTarget(t);
    }
    case Price: {
      settings::Ticker t[settings::kMaxTickers];
      return settings::tickers(t) > 0;
    }
    case Photo: return photos::count() > 0;
    case Air: return data::air().ok;
    case Forecast: return data::weather().days > 0;
    default: return data::weather().ok;
  }
}

const char* name(Id id) {
  static const char* k[] = {"clock",  "weather", "forecast", "air",       "uv",        "wind",  "sun",
                            "prayer", "hijri",   "moon",     "calendar",  "countdown", "price", "photo"};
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
    case Prayer: prayerScreen(time(nullptr)); break;
    case Hijri: hijriScreen(); break;
    case Moon: moonScreen(time(nullptr)); break;
    case Calendar: calendarScreen(now); break;
    case Countdown: countdownScreen(now); break;
    case Price: priceScreen(); break;
    case Photo:
      if (!photos::draw(cv())) placeholder("PHOTOS");
      break;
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
  time_t a = wake::next();
  char line[40] = "NO ALARM SET";
  if (a) {
    struct tm at;
    localtime_r(&a, &at);
    time_t nowT = mktime(const_cast<struct tm*>(&now));
    bool soon = a - nowT < 20 * 3600;  // within the night: no weekday needed
    if (soon) snprintf(line, sizeof(line), "ALARM %02d:%02d", at.tm_hour, at.tm_min);
    else snprintf(line, sizeof(line), "ALARM %s %02d:%02d", kDaysShort[at.tm_wday], at.tm_hour, at.tm_min);
  }
  cv().text(180, 292, line, kLight13, a ? c.dim : c.faint, Canvas::Centre, 4);
}

namespace {
uint16_t mix(uint8_t r0, uint8_t g0, uint8_t b0, uint8_t r1, uint8_t g1, uint8_t b1, float f) {
  f = constrain(f, 0.0f, 1.0f);
  return Canvas::rgb(r0 + (r1 - r0) * f, g0 + (g1 - g0) * f, b0 + (b1 - b0) * f);
}
}  // namespace

void alarmSunrise(const struct tm& now, float f) {
  cv().fill(0);
  // dim red (the night palette) -> warm amber
  uint16_t fg = mix(170, 0, 0, 255, 176, 80, f), dim = mix(95, 0, 0, 200, 120, 60, f);
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", now.tm_hour, now.tm_min);
  cv().text(180, 165, hm, kThin124, fg);
  char d[24];
  snprintf(d, sizeof(d), "%d %s", now.tm_mday, kMonths[now.tm_mon]);
  cv().text(180, 246, kDaysLong[now.tm_wday], kLight15, dim, Canvas::Centre, 5);
  cv().text(180, 270, d, kLight15, dim, Canvas::Centre, 5);
  cv().arc(180, 180, 167, 180, 180 + 180 * f, 1.6f, dim);  // the sun coming up the rim
}

void alarmRinging(const struct tm& now) {
  const uint16_t amber = Canvas::rgb(255, 176, 80), dim = Canvas::rgb(200, 120, 60);
  cv().fill(0);
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", now.tm_hour, now.tm_min);
  cv().text(180, 84, "GOOD MORNING", kLight15, dim, Canvas::Centre, 6);
  cv().text(180, 165, hm, kThin124, amber);
  cv().text(180, 252, "PRESS TO SNOOZE", kLight13, dim, Canvas::Centre, 4);
  cv().text(180, 276, "HOLD TO STOP", kLight13, dim, Canvas::Centre, 4);
  // a ring that breathes once a second
  float f = 0.5f + 0.5f * sinf(millis() / 1000.0f * TWO_PI);
  cv().arc(180, 180, 167, 0, 360, 1 + 2 * f, mix(120, 60, 20, 255, 176, 80, f));
}

void snoozeMark(time_t until) {
  struct tm t;
  localtime_r(&until, &t);
  char b[24];
  snprintf(b, sizeof(b), "SNOOZE · %02d:%02d", t.tm_hour, t.tm_min);
  cv().fillRect(90, 310, 180, 24, th().bg);
  cv().text(180, 322, b, kLight13, th().dim, Canvas::Centre, 3);
}

void alarmSet(int hour, int minute, int field) {
  const Theme& c = th();
  cv().fill(c.bg);
  cv().text(180, 92, "SET ALARM", kLight15, c.dim, Canvas::Centre, 6);
  char hh[4], mm[4];
  snprintf(hh, sizeof(hh), "%02d", hour);
  snprintf(mm, sizeof(mm), "%02d", minute);
  // the field being turned is bright and underlined, the other dim
  int wh = cv().textWidth(hh, kThin124), wc = cv().textWidth(":", kThin124), wm = cv().textWidth(mm, kThin124);
  int x0 = 180 - (wh + wc + wm) / 2;
  cv().text(x0, 172, hh, kThin124, field == 0 ? c.fg : c.dim, Canvas::Left);
  cv().text(x0 + wh, 172, ":", kThin124, c.dim, Canvas::Left);
  cv().text(x0 + wh + wc, 172, mm, kThin124, field == 1 ? c.fg : c.dim, Canvas::Left);
  int ux = field == 0 ? x0 : x0 + wh + wc, uw = field == 0 ? wh : wm;
  cv().fillRect(ux + 6, 222, uw - 12, 2, c.accent);
  cv().text(180, 262, field == 0 ? "HOUR: TURN, THEN PRESS" : "MINUTES: TURN, THEN PRESS", kLight13, c.dim,
            Canvas::Centre, 2);
  cv().text(180, 286, "HOLD TO SWITCH IT OFF", kLight13, c.faint, Canvas::Centre, 2);
}

void notice(const char* title, const char* time) {
  const Theme& c = th();
  cv().fill(c.bg);
  bool t = time && *time;
  cv().text(180, t ? 120 : 180, title, kLight15, c.fg, Canvas::Centre, 6);
  if (t) cv().text(180, 196, time, kThin84, c.fg);  // digits and colon only
}

void radar() {
  static data::Planes pl;  // about 4 KB: kept off the stack
  data::planes(pl);
  const Theme& c = th();
  const float R = 168, cx = 180, cy = 180, rad = pl.radiusNm, scale = R / rad;
  cv().fill(c.bg);
  for (float f : {1.0f / 3, 2.0f / 3, 1.0f}) cv().arc(cx, cy, R * f, 0, 360, 1, c.faint);
  cv().text(cx, cy - R + 14, "N", kRegular11, c.dim);
  cv().arc(cx, cy, 2.5f, 0, 360, 1, c.dim);
  time_t now = time(nullptr);
  struct Row {
    float dist, x, y;
    int i;
  };
  Row rows[data::kMaxPlanes];
  int n = 0;
  for (int i = 0; i < pl.n; i++) {
    const data::Plane& p = pl.p[i];
    // move it on from its last report along its track (Pultwerk01 does the same)
    float dt = (float)(now - p.t) + (millis() % 1000) / 1000.0f;
    float d = p.gs * dt / 3600, a = p.track * DEG_TO_RAD;
    float x = p.x + d * sinf(a), y = p.y + d * cosf(a);
    float dist = hypotf(x, y);
    if (dist <= rad * 1.02f) rows[n++] = {dist, x, y, i};
  }
  std::sort(rows, rows + n, [](const Row& a, const Row& b) { return a.dist < b.dist; });
  const uint16_t near = c.fg, other = display::night() ? c.dim : Canvas::rgb(205, 205, 210);
  for (int k = n - 1; k >= 0; k--) {  // the nearest drawn last, on top
    const data::Plane& p = pl.p[rows[k].i];
    float px = cx + rows[k].x * scale, py = cy - rows[k].y * scale;
    // the trail, fading in towards the plane
    float lx = 0, ly = 0;
    for (int j = 0; j <= p.trail; j++) {
      float tx = j < p.trail ? cx + p.tx[j] * scale : px, ty = j < p.trail ? cy - p.ty[j] * scale : py;
      if (j > 0) {
        int g = 30 + 90 * j / max(1, p.trail);
        uint16_t col = display::night() ? Canvas::rgb(g * 2 / 3, 0, 0) : Canvas::rgb(g, g, g + 4);
        cv().line(lx, ly, tx, ty, 1, col);
      }
      lx = tx;
      ly = ty;
    }
    // the arrow: tip, left wing, notch, right wing
    float a = p.track * DEG_TO_RAD, ux = sinf(a), uy = -cosf(a);
    const float L = 9.5f, Wd = 4.6f;
    float tipx = px + ux * L, tipy = py + uy * L;
    float lxw = px - ux * L * 0.6f - uy * Wd, lyw = py - uy * L * 0.6f + ux * Wd;
    float rxw = px - ux * L * 0.6f + uy * Wd, ryw = py - uy * L * 0.6f - ux * Wd;
    float nx = px - ux * L * 0.2f, ny = py - uy * L * 0.2f;
    uint16_t col = k == 0 ? near : other;
    cv().triangle(tipx, tipy, lxw, lyw, nx, ny, col);
    cv().triangle(tipx, tipy, nx, ny, rxw, ryw, col);
    if (k == 0) cv().arc(px, py, 12, 0, 360, 1, c.dim);
  }
  if (n) {
    const data::Plane& p = pl.p[rows[0].i];
    cv().text(cx, 300, p.name[0] ? p.name : p.hex, kLight15, c.fg, Canvas::Centre, 3);
    char alt[16] = "", sub[40];
    if (p.alt >= 18000) snprintf(alt, sizeof(alt), "FL%03d", p.alt / 100);
    else if (p.alt >= 0) snprintf(alt, sizeof(alt), "%d,%03d FT", p.alt / 1000, p.alt % 1000);
    if (p.alt >= 0 && p.alt < 1000) snprintf(alt, sizeof(alt), "%d FT", p.alt);
    snprintf(sub, sizeof(sub), "%s%s%.1f NM", alt, alt[0] ? "  ·  " : "", rows[0].dist);
    cv().text(cx, 322, sub, kLight13, c.dim);
  } else {
    cv().text(cx, 306, pl.ok ? "NO AIRCRAFT" : "LOOKING FOR AIRCRAFT", kLight13, c.dim, Canvas::Centre, 5);
  }
  char r[12];
  snprintf(r, sizeof(r), "%d NM", (int)rad);
  cv().text(cx, cy - R + 30, r, kRegular11, c.faint, Canvas::Centre, 2);
}

void pauseMark() {
  const uint16_t c = th().dim;
  cv().line(174, 322, 174, 334, 2, c);
  cv().line(186, 322, 186, 334, 2, c);
}
}  // namespace screens
