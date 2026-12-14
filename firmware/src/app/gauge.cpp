#include "gauge.h"

#include <Preferences.h>
#include <time.h>

#include "data.h"
#include "pins.h"
#include "settings.h"

namespace gauge {
namespace {
float shown = -1;            // value 0..100 the needle shows; -1 = never set
uint32_t releaseAt = 0;      // when to stop driving the servo
constexpr int kServoCh = 2;  // LEDC channel 2 = timer 1 (backlight is 0)
Metric cur = Outdoor;

const char* kIds[kMetrics] = {"outdoor", "humidity", "air", "prayer", "daylight", "ticker"};
const char* kNames[kMetrics] = {"Outdoor temperature", "Humidity", "Air quality", "Next prayer",
                                "Daylight", "First ticker"};
const char* kDescs[kMetrics] = {
    "0 to 50 °C across the dial.",
    "Relative humidity, 0 to 100 %.",
    "European air quality index, 0 (good) to 100 (very poor).",
    "Walks from the last prayer (0) to the next one (100), then drops back.",
    "Sunrise (0) to sunset (100), like a sun clock.",
    "The first ticker's change today: -5 % at 0, unchanged in the middle, +5 % at 100."};

void servoWrite(int us) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pins::kServo, (uint32_t)us * 16384 / 20000);
#else
  ledcWrite(kServoCh, (uint32_t)us * 16384 / 20000);
#endif
}

void servoAttach() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pins::kServo, 50, 14, kServoCh);
#else
  ledcSetup(kServoCh, 50, 14);
  ledcAttachPin(pins::kServo, kServoCh);
#endif
}

void servoRelease() {
  servoWrite(0);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(pins::kServo);
#else
  ledcDetachPin(pins::kServo);
#endif
  pinMode(pins::kServo, INPUT);
}

void moveTo(float v) {
  servoAttach();
  servoWrite(kUs0 + (int)((kUs100 - kUs0) * v / 100));
  shown = v;
  releaseAt = millis() + 800;  // time to travel, then let go (Pultwerk01's settle_seconds 0.6)
}

// Last and next prayer around `now` (today's and tomorrow's times; before
// today's Fajr, the last one is today's Isha a day earlier).
bool prayerSpan(const data::Prayer& p, time_t now, time_t& last, time_t& next, int& nextIdx) {
  if (!p.ok) return false;
  last = p.at[0][data::kPrayers - 1] - 86400;
  for (int d = 0; d < 2; d++)
    for (int i = 0; i < data::kPrayers; i++) {
      time_t t = p.at[d][i];
      if (!t) continue;
      if (t > now) {
        next = t;
        nextIdx = i;
        return last > 0 && last < next;
      }
      last = t;
    }
  return false;
}

// The current value 0..100 and its text; false if there is no data.
bool current(float& v, String& label, String& value) {
  char b[24];
  time_t now = time(nullptr);
  switch (cur) {
    case Outdoor: {
      data::Weather w = data::weather();
      if (!w.ok) return false;
      v = w.temp * 100 / 50;  // 0-50 °C
      label = "OUTSIDE";
      snprintf(b, sizeof(b), "%d\x7F" "C", (int)lroundf(w.temp));
      break;
    }
    case Humidity: {
      data::Weather w = data::weather();
      if (!w.ok) return false;
      v = w.humidity;
      label = "HUMIDITY";
      snprintf(b, sizeof(b), "%d%%", (int)lroundf(w.humidity));
      break;
    }
    case Air: {
      data::Air a = data::air();
      if (!a.ok) return false;
      v = a.aqi;
      label = "AIR QUALITY";
      snprintf(b, sizeof(b), "AQI %d", (int)lroundf(a.aqi));
      break;
    }
    case Prayer: {
      time_t last = 0, next = 0;
      int i = 0;
      if (!prayerSpan(data::prayer(), now, last, next, i)) return false;
      v = fraction(last, next, now);
      String n = data::kPrayerNames[i];
      n.toUpperCase();
      label = n + " IN";
      long s = next - now;
      snprintf(b, sizeof(b), "%ld:%02ld", s / 3600, s % 3600 / 60);
      break;
    }
    case Daylight: {
      data::Weather w = data::weather();
      if (!w.ok || !w.sunrise[0] || !w.sunset[0]) return false;
      v = fraction(w.sunrise[0], w.sunset[0], now);
      label = "DAYLIGHT";
      snprintf(b, sizeof(b), "%d%%", (int)lroundf(v));
      break;
    }
    case Ticker: {
      settings::Ticker tk[settings::kMaxTickers];
      if (!settings::tickers(tk)) return false;
      data::Quote q = data::quote(tk[0].symbol);
      if (!q.ok || !q.prev) return false;
      float chg = (q.price / q.prev - 1) * 100;
      v = tickerPos(chg);
      label = tk[0].label;
      snprintf(b, sizeof(b), "%+.2f%%", chg);
      break;
    }
    default:
      return false;
  }
  value = b;
  v = constrain(v, 0.0f, 100.0f);
  return true;
}
}  // namespace

const char* metricId(Metric m) { return m < kMetrics ? kIds[m] : ""; }
const char* metricName(Metric m) { return m < kMetrics ? kNames[m] : ""; }
const char* metricDesc(Metric m) { return m < kMetrics ? kDescs[m] : ""; }
int metricFromId(const char* id) {
  for (int i = 0; i < kMetrics; i++)
    if (id && !strcmp(id, kIds[i])) return i;
  return -1;
}

float fraction(time_t from, time_t to, time_t now) {
  if (to <= from) return 0;
  float f = (float)(now - from) * 100 / (float)(to - from);
  return constrain(f, 0.0f, 100.0f);
}

float tickerPos(float changePct) { return constrain(50 + changePct * 10, 0.0f, 100.0f); }

void begin() {
  pinMode(pins::kServo, INPUT);  // undriven: the servo stays where it is
  Preferences p;
  p.begin("misc", true);
  uint8_t m = p.getUChar("gauge", Outdoor);
  p.end();
  cur = m < kMetrics ? (Metric)m : Outdoor;
}

Metric metric() { return cur; }

void setMetric(Metric m) {
  if (m >= kMetrics) return;
  cur = m;
  shown = -1;  // move to the new reading at the next loop
  Preferences p;
  p.begin("misc", false);
  p.putUChar("gauge", m);
  p.end();
}

bool reading(String& label, String& value) {
  float v;
  return current(v, label, value);
}

void loop(bool night) {
  if (releaseAt && (int32_t)(millis() - releaseAt) >= 0) {
    releaseAt = 0;
    servoRelease();
  }
  if (night) return;  // quiet hours: the needle stays put
  float v;
  String label, value;
  if (!current(v, label, value)) return;
  if (shown < 0 || fabsf(v - shown) >= 1) moveTo(v);
}
}  // namespace gauge
