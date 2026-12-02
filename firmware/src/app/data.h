// Data from the internet, fetched in a background task on core 0 so the
// screen and knobs never wait. No accounts; the same requests as Pultwerk01:
//   weather + forecast   Open-Meteo, every 10 min
//   air quality          Open-Meteo, every 30 min
//   prayer times, Hijri  aladhan.com, Umm al-Qura (method 4, calendarMethod UAQ),
//                        today and tomorrow, again when the date changes
//   prices               Yahoo Finance chart API, every 5 min per ticker
//   planes               airplanes.live (adsb.lol if it fails), every 3 s, only while the radar is on
// Location: brief §6 item 6, Riyadh.
#pragma once
#include <Arduino.h>
#include <time.h>

namespace data {
constexpr float kLat = 24.7136f, kLon = 46.6753f;

struct Day {
  int wday;      // 0 = Sunday
  int code;      // WMO weather code
  float hi, lo;
};

struct Weather {
  bool ok = false;
  time_t at = 0;            // when fetched
  float temp = 0, humidity = 0, wind = 0, windDir = 0, uv = 0, uvMax = 0, hi = 0, lo = 0;
  int code = 0;
  bool isDay = true;
  time_t sunrise[2] = {0, 0}, sunset[2] = {0, 0};  // today, tomorrow
  Day forecast[3];          // tomorrow and the two days after
  int days = 0;
};

struct Air {
  bool ok = false;
  time_t at = 0;
  float aqi = 0, pm25 = 0, pm10 = 0;  // European AQI
};

constexpr int kPrayers = 5;
extern const char* const kPrayerNames[kPrayers];  // Fajr, Dhuhr, Asr, Maghrib, Isha

struct Prayer {
  bool ok = false;
  int forYday = -1;              // the day (tm_yday) "today" refers to
  time_t at[2][kPrayers] = {};   // today, tomorrow
  int hDay = 0, hMonth = 0, hYear = 0;  // today's Hijri (Umm al-Qura) date
};

struct Quote {
  bool ok = false;
  time_t at = 0;
  char symbol[17] = "";
  float price = 0, prev = 0;
  float closes[40];
  int n = 0;
};

// Planes for the radar, as Pultwerk01's Data.ingest_planes: positions in
// nautical miles from the radar's centre (x east, y north), the last 8 as a trail.
constexpr int kMaxPlanes = 40, kTrail = 8;
struct Plane {
  char hex[8] = "";
  char name[10] = "";  // callsign, else registration, else hex
  float x = 0, y = 0;  // nm
  float track = 0, gs = 0;  // degrees, knots
  int alt = -1;        // ft, -1 unknown
  time_t t = 0;        // when seen
  float tx[kTrail], ty[kTrail];
  int trail = 0;
};
struct Planes {
  bool ok = false;     // at least one answer since the radar came on
  float radiusNm = 20;
  int n = 0;
  Plane p[kMaxPlanes];
};
void radarActive(bool on);  // fetch planes only while the radar shows
// Where the planes came from last, or why there are none, for the page.
// (3 Dec 2026: airplanes.live answers 403 and asks API users to email them;
// adsb.lol answers but has no receivers near Riyadh.)
String radarSource();
// Copies the planes into `out` (about 4 KB: keep it static, not on a stack).
void planes(Planes& out);

void begin();  // starts the task; it waits for Wi-Fi and the clock by itself
Weather weather();  // a copy
Air air();
Prayer prayer();
// The latest quote for this symbol (ok = false if none yet).
Quote quote(const char* symbol);
// Symbols with a live quote, for the page.
int liveSymbols(char out[][17], int max);
}  // namespace data
