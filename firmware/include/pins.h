// Kapselwerk pin map: the one place GPIO numbers live.
//
// Must match the brief's §5 and hardware/wiring/kapselwerk-wiring_v2.md (§1, §4, §5).
// If they ever differ, ask in the brief's §10 before changing anything here.
//
// Plan B (wiring chart §1) moves five wires off the S3's back row. Badr reports
// which plan after seating the S3; to switch, build with -DKAPSEL_PLAN_B=1
// (or change the default below).
#pragma once
#include <stdint.h>

#ifndef KAPSEL_PLAN_B
#define KAPSEL_PLAN_B 0
#endif

namespace pins {

// Round screen, EstarDyn 2.1" GC9B72, 360 x 360, SPI (FSPI IO-MUX pins)
constexpr int kScreenSck  = 12;
constexpr int kScreenMosi = 11;
constexpr int kScreenCs   = 10;
constexpr int kScreenDc   = 9;
constexpr int kScreenRst  = 14;

// Sound: MAX98357A I²S amp + speaker (DEC-02, wiring chart v2). SD and GAIN
// unconnected: on, mono mix, 9 dB.
constexpr int kI2sBclk = 16;
constexpr int kI2sLrc  = 17;
constexpr int kI2sDin  = 18;

// SG90 gauge servo, LEDC 50 Hz
constexpr int kServo = 4;

// Keys. NEXT = the KY-040's push switch, RADAR = the MX switch. Both to GND,
// internal pull-ups, ~10 ms debounce.
constexpr int kKeyNext  = 5;
constexpr int kKeyRadar = 47;  // was 6 until 15 Dec (brief §10 PINS-01)

#if KAPSEL_PLAN_B
constexpr int kScreenBl  = 13;
constexpr int kEncClk    = 15;
constexpr int kEncDt     = 7;
constexpr int kI2cScl    = 8;
constexpr int kI2cSda    = 1;    // no front-row pin left: stays on the back row
#else
constexpr int kScreenBl  = 21;   // backlight, LEDC PWM
constexpr int kEncClk    = 39;   // KY-040 CLK
constexpr int kEncDt     = 40;   // KY-040 DT
constexpr int kI2cScl    = 2;    // OLED + BH1750
constexpr int kI2cSda    = 1;
#endif

// On the S3 board itself (NULLLAB DevKitC-1 clone, same listing as Crankpad):
// the RGB LED is on 38 on this revision, 48 on some others.
constexpr int kRgbLed = 38;
constexpr int kRgbLedAlt = 48;

// I²C addresses
constexpr uint8_t kOledAddr = 0x3C;
constexpr uint8_t kBh1750Addr = 0x23;   // ADDR to GND

}  // namespace pins
