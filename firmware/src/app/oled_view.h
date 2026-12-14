// The 0.91" OLED next to the gauge (brief §7 "OLED as a second display").
//
// Shows the items chosen on the page (Badr, 3 Dec: configurable; outdoor
// temperature until then), one at a time, rotating every 6 s: a small label
// on top and the value large under it. Off at night. Moves by a pixel every
// 3 minutes so static text doesn't burn in. Looks for the module every 30 s,
// so a replacement is picked up without a restart.
#pragma once
#include <Arduino.h>

namespace oled_view {
enum Item : uint8_t { Outdoor, Time, Date, Hijri, Prayer, Alarm, Ticker, Gauge, kItems };  // Gauge: what the needle shows
const char* itemId(Item i);    // for the page: "outdoor", "time", ...
const char* itemName(Item i);  // "Outdoor temperature", ...
int itemFromId(const char* id);

void begin();
void loop(bool night);  // every 250 ms is plenty
uint8_t items();        // bit per Item
void setItems(uint8_t mask);  // saved; 0 = blank (still off at night)
bool present();
String showing();       // "OUT 24°C" for the page
}  // namespace oled_view
