#pragma once
#include <stdint.h>

namespace kapselwerk_bench {
enum class Page { Home, Timer, Inputs };
enum class TimerState { Ready, Running, Paused, Done };
enum class ButtonEvent { None, Click, Hold };

// Portable input debouncer. A hold consumes the subsequent release.
class Button {
 public:
  void begin(bool pressed, uint32_t now) {
    raw_ = stable_ = pressed;
    changed_ = down_ = now;
    consumed_ = pressed;  // A button held during boot must first be released.
  }
  ButtonEvent update(bool pressed, uint32_t now, uint32_t holdMs = 0) {
    if (pressed != raw_) { raw_ = pressed; changed_ = now; }
    if (raw_ != stable_ && uint32_t(now - changed_) >= 25) {
      stable_ = raw_;
      if (stable_) { down_ = now; consumed_ = false; }
      else if (!consumed_) return ButtonEvent::Click;
    }
    if (holdMs && raw_ && stable_ && !consumed_ &&
        uint32_t(now - down_) >= holdMs) {
      consumed_ = true;
      return ButtonEvent::Hold;
    }
    return ButtonEvent::None;
  }
 private:
  bool raw_ = false, stable_ = false, consumed_ = false;
  uint32_t changed_ = 0, down_ = 0;
};

// Valid Gray-code transitions add/subtract; contact bounce cancels itself.
// Set edgesPerDetent to 2 or 4 after checking the actual encoder in INPUTS.
class Quadrature {
 public:
  explicit Quadrature(uint8_t edgesPerDetent = 4) : edges_(edgesPerDetent) {}
  void begin(uint8_t state) { previous_ = state & 3; partial_ = 0; }
  int update(uint8_t state) {
    state &= 3;
    static constexpr int8_t delta[16] = {
       0,-1, 1, 0,  1, 0, 0,-1, -1, 0, 0, 1,  0, 1,-1, 0
    };
    if ((previous_ ^ state) == 3) partial_ = 0; // Lost/invalid transition.
    else partial_ += delta[(previous_ << 2) | state];
    previous_ = state;
    if (partial_ >= edges_) { partial_ -= edges_; return 1; }
    if (partial_ <= -int(edges_)) { partial_ += edges_; return -1; }
    return 0;
  }
 private:
  uint8_t previous_ = 0, edges_;
  int8_t partial_ = 0;
};

class Model {
 public:
  Page page = Page::Home;
  TimerState timer = TimerState::Ready;
  bool sleeping = false;
  int choice = 0;
  uint32_t durationMs = 60000;
  int32_t position = 0;

  void tick(uint32_t now) {
    if (timer == TimerState::Running && elapsed(now) >= durationMs) {
      accumulated_ = durationMs;
      timer = TimerState::Done;
    }
  }
  void turn(int steps, uint32_t now) {
    tick(now);
    if (sleeping) return;
    position += steps;
    if (page == Page::Home) choice = ((choice + steps) % 2 + 2) % 2;
    if (page == Page::Timer && timer == TimerState::Ready) {
      int64_t wanted = int64_t(durationMs) + int64_t(steps) * 15000;
      durationMs = uint32_t(wanted < 15000 ? 15000 :
                           wanted > 3600000 ? 3600000 : wanted);
    }
  }
  void click(uint32_t now) {
    tick(now);
    if (sleeping) { sleeping = false; return; }
    if (page == Page::Home) { page = choice == 0 ? Page::Timer : Page::Inputs; return; }
    if (page != Page::Timer) return;
    switch (timer) {
      case TimerState::Ready:
        accumulated_ = 0; started_ = now; timer = TimerState::Running; break;
      case TimerState::Running:
        accumulated_ = elapsed(now); timer = TimerState::Paused; break;
      case TimerState::Paused:
        started_ = now; timer = TimerState::Running; break;
      case TimerState::Done:
        accumulated_ = 0; timer = TimerState::Ready; break;
    }
  }
  void back(uint32_t now) {
    tick(now);
    if (sleeping) { sleeping = false; return; }
    page = Page::Home;
  }
  void holdBack(uint32_t now) {
    tick(now);
    sleeping = !sleeping;
  }
  uint32_t elapsed(uint32_t now) const {
    uint32_t value = accumulated_;
    if (timer == TimerState::Running) value += uint32_t(now - started_);
    return value > durationMs ? durationMs : value;
  }
  uint32_t remaining(uint32_t now) const { return durationMs - elapsed(now); }
  uint8_t progress(uint32_t now) const {
    return uint8_t(uint64_t(elapsed(now)) * 100 / durationMs);
  }
 private:
  uint32_t started_ = 0, accumulated_ = 0;
};
} // namespace kapselwerk_bench
