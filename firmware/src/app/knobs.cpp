#include "knobs.h"

#include <esp_timer.h>

#include "pins.h"

namespace knobs {
namespace {
volatile int32_t detents = 0;
int32_t taken = 0;
uint8_t state = 3, entry = 3;
bool armed = false;

void step(uint8_t s) {
  if (state == 3) entry = s;  // just left rest
  if (s == 0) armed = true;   // passed the middle of the cycle
  if (s == 3) {               // back at rest: one click
    if (armed) {
      int8_t dir = state == 2 ? 1 : state == 1 ? -1 : entry == 1 ? 1 : entry == 2 ? -1 : 0;
      detents += dir;
    }
    armed = false;
  }
  state = s;
}

void sample(void*) {
  static uint8_t last = 3, same = 0;
  uint8_t s = (digitalRead(pins::kEncClk) << 1) | digitalRead(pins::kEncDt);
  if (s == last) {
    if (same < 2) same++;
  } else {
    last = s;
    same = 1;
  }
  if (same == 2 && s != state) step(s);
}

struct Key {
  int pin;
  bool doubles;  // report double clicks (and delay single ones)
  bool raw = false, down = false, longSent = false, pending = false, second = false;
  uint32_t rawSince = 0, downAt = 0, pendingAt = 0;
  static constexpr uint32_t kDoubleMs = 350;
  Key(int p, bool d) : pin(p), doubles(d) {}
  Press poll() {
    uint32_t now = millis();
    if (pending && !down && now - pendingAt > kDoubleMs) {  // no second press came
      pending = false;
      return Press::Short;
    }
    bool r = digitalRead(pin) == LOW;
    if (r != raw) {
      raw = r;
      rawSince = now;
    }
    if (raw != down && now - rawSince >= 10) {  // 10 ms debounce
      down = raw;
      if (down) {
        downAt = now;
        longSent = false;
        // the second press of a double click: it went down within the window
        if (pending && now - pendingAt <= kDoubleMs) {
          pending = false;
          second = true;
        }
      } else if (!longSent) {
        if (!doubles) return Press::Short;
        if (second) {
          second = false;
          return Press::Double;
        }
        pending = true;
        pendingAt = now;
      } else {
        second = false;
      }
    }
    if (down && !longSent && now - downAt >= 1500) {
      longSent = true;
      pending = false;
      return Press::Long;
    }
    return Press::None;
  }
};
Key keyNext(pins::kKeyNext, false), keyRadar(pins::kKeyRadar, true);
}  // namespace

void begin() {
  for (int p : {pins::kEncClk, pins::kEncDt, pins::kKeyNext, pins::kKeyRadar}) pinMode(p, INPUT_PULLUP);
  state = (digitalRead(pins::kEncClk) << 1) | digitalRead(pins::kEncDt);
  static esp_timer_handle_t t;
  esp_timer_create_args_t a = {};
  a.callback = sample;
  a.name = "enc";
  esp_timer_create(&a, &t);
  esp_timer_start_periodic(t, 500);
}

int takeTurns() {
  int32_t d = detents;
  int n = d - taken;
  taken = d;
  return n;
}

Press next() { return keyNext.poll(); }
Press radar() { return keyRadar.poll(); }
}  // namespace knobs
