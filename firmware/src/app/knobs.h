// NEXT (KY-040 encoder + its push) and RADAR (MX switch).
//
// The encoder is sampled every 0.5 ms and a state counts once it has read the
// same for 1 ms; one click = one full cycle back to rest (CLK=1 DT=1). Decoding
// from interrupts miscounted on the bench (contact bounce, 1 Dec).
#pragma once
#include <Arduino.h>

namespace knobs {
void begin();
// Clicks turned since the last call: + clockwise, - anticlockwise.
int takeTurns();
enum class Press { None, Short, Long, Double };
// Poll from loop(). A long press is reported once the key has been held 1.5 s.
// RADAR also reports a double click (the second press going down within 350 ms
// of the first release); its single
// press therefore arrives 350 ms after release. NEXT's press is immediate.
Press next();
Press radar();
}  // namespace knobs
