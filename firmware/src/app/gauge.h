// The needle gauge (SG90 on GPIO 4): the outdoor temperature (brief §10
// SCREENS-01), 0-50 °C across the fixed 0-100 dial. The servo is driven only
// while it moves, then released, so it doesn't hum; at night it doesn't move.
// (The OLED next to it is oled_view.h.)
#pragma once
#include <Arduino.h>

namespace gauge {
// Calibration from the bring-up servo test (`gauge_us_0` / `gauge_us_100`,
// brief §8). Same sense as Pultwerk01 until the bench says otherwise.
constexpr int kUs0 = 2167, kUs100 = 833;
constexpr float kTempMin = 0, kTempMax = 50;

void begin();
void loop(bool night);  // call often; reads the weather itself
}  // namespace gauge
