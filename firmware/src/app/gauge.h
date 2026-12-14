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
// Calibration from the bring-up servo test (`gauge_us_0` / `gauge_us_100`,
// brief §8). Same sense as Pultwerk01 until the bench says otherwise.
constexpr int kUs0 = 2167, kUs100 = 833;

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
// Pure mappings onto the dial, 0..100, for the tests.
float fraction(time_t from, time_t to, time_t now);  // clamped
float tickerPos(float changePct);
}  // namespace gauge
