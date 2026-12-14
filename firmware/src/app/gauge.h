// The needle gauge (SG90 on GPIO 4) behind the fixed 0-100 dial. What it
// shows is chosen on the page (Badr, 15 Dec; outdoor temperature until then,
// brief §10 SCREENS-01):
//   outdoor   outdoor temperature, 0-50 °C
//   humidity  relative humidity, 0-100 %
//   air       European air quality index, 0-100 (over 100 = extremely poor)
//   prayer    time from the last prayer (0) to the next one (100)
//   daylight  sunrise (0) to sunset (100)
//   ticker    the first ticker's change today, -5 % (0) .. 0 (50) .. +5 % (100)
// The servo is driven only while it moves, then released, so it doesn't hum;
// at night it doesn't move. With no data for the choice the needle stays put.
// (The OLED next to it is oled_view.h; its "gauge" item names the reading.)
#pragma once
#include <Arduino.h>

namespace gauge {
// Default servo pulses for the dial's ends (Pultwerk01's sense). Each end
// can be nudged from the page and is saved (brief §8 gauge_us_0/_100).
constexpr int kUs0 = 2167, kUs100 = 833;
constexpr int kUsMin = 500, kUsMax = 2500;  // the SG90's safe pulse range

enum Metric : uint8_t { Outdoor, Humidity, Air, Prayer, Daylight, Ticker, kMetrics };
const char* metricId(Metric m);    // for the page: "outdoor", "humidity", ...
const char* metricName(Metric m);  // "Outdoor temperature", ...
const char* metricDesc(Metric m);  // what 0 and 100 mean
int metricFromId(const char* id);  // -1 if unknown

void begin();           // loads the saved choice
void loop(bool night);  // call often; reads the data itself
Metric metric();
void setMetric(Metric m);  // saved; the needle moves to it at once (by day)
// The reading for the OLED and the page: label "HUMIDITY", value "40%".
// False if there is no data for it yet.
bool reading(String& label, String& value);
// Fitting the needle (page, brief §8): hold the needle at 0, 50 or 100 so it
// can be pressed onto the shaft and the ends trimmed. The servo stays driven
// (it may hum) until hold(-1), or by itself after kHoldMs. Works day or night.
constexpr uint32_t kHoldMs = 120000;
void hold(int at);  // 0, 50 or 100; -1 ends it and the needle goes back to the reading
int holding();      // 0, 50, 100 or -1
// Moves one end by `dir` (-1 = left on the dial, +1 = right) times `us` µs,
// saves it, and shows that end. False (nothing changed) if `end` isn't 0 or
// 100 or the pulse would leave kUsMin..kUsMax.
bool nudge(int end, int dir, int us);
void resetCalibration();
int us0();
int us100();
// Pure mappings onto the dial, 0..100, for the tests.
float fraction(time_t from, time_t to, time_t now);  // clamped
float tickerPos(float changePct);
}  // namespace gauge
