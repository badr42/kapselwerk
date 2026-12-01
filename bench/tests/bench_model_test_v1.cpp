#include "../kapselwerk_bench_v1/bench_model_v1.h"
#include <assert.h>
#include <initializer_list>
#include <stdio.h>
using namespace kapselwerk_bench;

int main() {
  { // A bouncing contact reverses itself; one full cycle emits one step.
    Quadrature q; q.begin(3); int sum = 0;
    for (uint8_t s : {uint8_t(1), uint8_t(3), uint8_t(1), uint8_t(0), uint8_t(2), uint8_t(3)})
      sum += q.update(s);
    assert(sum == 1);
    for (uint8_t s : {uint8_t(2), uint8_t(0), uint8_t(1), uint8_t(3)}) sum += q.update(s);
    assert(sum == 0);
    q.begin(3); assert(q.update(0) == 0); // Invalid jump is discarded.
  }
  { // Hold emits once and consumes release, even with press/release bounce.
    Button b; b.begin(false, 0);
    assert(b.update(true, 1, 1500) == ButtonEvent::None);
    assert(b.update(false, 8, 1500) == ButtonEvent::None);
    assert(b.update(true, 12, 1500) == ButtonEvent::None);
    assert(b.update(true, 37, 1500) == ButtonEvent::None);
    assert(b.update(true, 1537, 1500) == ButtonEvent::Hold);
    assert(b.update(true, 1600, 1500) == ButtonEvent::None);
    b.update(false, 1700, 1500);
    assert(b.update(false, 1725, 1500) == ButtonEvent::None);
    b.update(true, 1800, 1500); b.update(true, 1825, 1500);
    b.update(false, 1900, 1500);
    assert(b.update(false, 1925, 1500) == ButtonEvent::Click);
  }
  { // Boot-held button must be released before clicks can be recognised.
    Button b; b.begin(true, 0);
    assert(b.update(true, 2000, 1500) == ButtonEvent::None);
    b.update(false, 2010, 1500);
    assert(b.update(false, 2040, 1500) == ButtonEvent::None);
  }
  { // Navigation does not stop a timer; pausing excludes the paused time.
    Model m; m.click(0); m.click(100); assert(m.timer == TimerState::Running);
    m.back(10100); assert(m.page == Page::Home); assert(m.remaining(10100) == 50000);
    m.click(10100); m.click(10100); assert(m.timer == TimerState::Paused);
    assert(m.remaining(50100) == 50000);
    m.click(50100); assert(m.remaining(60100) == 40000);
    m.tick(100100); assert(m.timer == TimerState::Done); assert(m.progress(100100) == 100);
    m.click(100101); assert(m.timer == TimerState::Ready); assert(m.remaining(100101) == 60000);
  }
  { // Sleep does not pause elapsed time; wake consumes the click.
    Model m; m.click(0); m.click(1); m.holdBack(1000);
    assert(m.sleeping); m.turn(3, 2000); assert(m.position == 0);
    m.tick(60001); assert(m.timer == TimerState::Done); assert(m.sleeping);
    m.click(60002); assert(!m.sleeping); assert(m.timer == TimerState::Done);
  }
  { // Monotonic millisecond rollover is safe for this bounded timer.
    Model m; m.click(0xfffffff0u); m.click(0xfffffff0u);
    assert(m.remaining(0x10u) == 60000 - 32);
  }
  { // Range clamps and in-progress turns cannot alter a running duration.
    Model m; m.turn(-1, 0); assert(m.choice == 1); m.turn(1, 0);
    m.click(0); m.turn(-10000, 0); assert(m.durationMs == 15000);
    m.turn(10000, 0); assert(m.durationMs == 3600000);
    m.click(0); m.turn(-200, 1); assert(m.durationMs == 3600000);
  }
  puts("PASS: quadrature, bounce/hold, boot input, timer navigation/pause, sleep/wake, rollover, bounds");
}
