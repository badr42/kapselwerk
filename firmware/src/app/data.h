// Data from the internet, fetched in a background task on core 0 so the
// screen and knobs never wait: weather and forecast every 10 min, air quality
// every 30 min, from Open-Meteo (no account; same requests as Pultwerk01's
// fetch_weather / fetch_aqi). Location: brief §6 item 6, Riyadh.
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

void begin();  // starts the task; it waits for Wi-Fi and the clock by itself
Weather weather();  // a copy
Air air();
}  // namespace data
