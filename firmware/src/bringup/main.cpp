// Kapselwerk bring-up firmware v1.
//
// A serial menu (115200 baud) with one check per step of the wiring chart's §6
// (hardware/wiring/kapselwerk-wiring_v1.md). Nothing here is the product: it
// exists to prove the S3 and each part as it gets wired, in order.
//
// Type a letter and press Enter (or not: single keys work too). `h` lists them.

#include <Arduino.h>
#include <Wire.h>
#include <esp_flash.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <driver/i2s.h>

#include "gc9b72.h"
#include "oled.h"
#include "pins.h"

#ifndef ESP_ARDUINO_VERSION_MAJOR
#include <esp_arduino_version.h>
#endif

// ---------------------------------------------------------------------------
// LEDC, behind one small interface so core 2.x and 3.x both build.
// Channels on separate timers: backlight 0 (timer 0), servo 2 (timer 1),
// (Sound is I²S now, not LEDC.)
// ---------------------------------------------------------------------------
namespace pwm {
constexpr int kChBacklight = 0, kChServo = 2;

void attach(int pin, int ch, uint32_t freq, uint8_t bits) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttachChannel(pin, freq, bits, ch);
#else
  ledcSetup(ch, freq, bits);
  ledcAttachPin(pin, ch);
#endif
}
void write(int pin, int ch, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)ch;
  ledcWrite(pin, duty);
#else
  (void)pin;
  ledcWrite(ch, duty);
#endif
}
void tone(int pin, int ch, uint32_t freq) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)ch;
  ledcWriteTone(pin, freq);
#else
  (void)pin;
  ledcWriteTone(ch, freq);
#endif
}
void detach(int pin) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(pin);
#else
  ledcDetachPin(pin);
#endif
}
}  // namespace pwm

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
static Oled oled;
static bool oledOk = false;
static bool i2cStarted = false;
static bool bhOk = false;

static Gc9b72 lcd;
static bool lcdStarted = false;
static int backlight = 200;  // 0..255

// Servo calibration (brief §8 proposes gauge_us_0 / gauge_us_100). The dial
// spans 120 deg; on a 0.5-2.5 ms SG90 that is 1500 +/- 667 us. Which end is 0
// depends on how the servo sits: same sense as Pultwerk01 (zero at the high
// pulse) until the bench says otherwise.
static int servoUs0 = 2167;
static int servoUs100 = 833;
static int servoHeld = -1;  // -1 none, 0 / 50 / 100 = which point is held
static bool servoOn = false;

// Encoder, decoded in an interrupt: every valid quadrature edge is +-1.
static volatile int32_t encEdges = 0;
static volatile uint8_t encState = 0;
static volatile uint32_t encBad = 0;  // impossible transitions (bounce / noise)
static volatile int32_t encDetents = 0;
static volatile uint8_t encEntry = 3;
static volatile bool encArmed = false;
static int edgesPerDetent = 4;

enum class Live { None, Lux, Knobs };
static Live live = Live::None;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
static void say(const char* fmt, ...) {
  char buf[256];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.print(buf);
}

static const char* passFail(bool ok) { return ok ? "PASS" : "FAIL"; }

static void oledMessage(const char* big, const char* small) {
  if (!oledOk) return;
  oled.clear();
  oled.text(0, 0, big, 2);
  oled.text(0, 22, small, 1);
  oled.show();
}

static void i2cBegin() {
  if (i2cStarted) return;
  Wire.begin(pins::kI2cSda, pins::kI2cScl, 400000);
  Wire.setTimeOut(20);
  i2cStarted = true;
}

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// ---------------------------------------------------------------------------
// Step 1: the S3 alone
// ---------------------------------------------------------------------------
static const char* resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "crash (panic)";
    case ESP_RST_INT_WDT: return "interrupt watchdog";
    case ESP_RST_TASK_WDT: return "task watchdog";
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_BROWNOUT: return "BROWNOUT (supply sagged)";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_EXT: return "reset pin";
    default: return "other";
  }
}

// Returns true when flash and PSRAM match the N16R8 the brief specifies.
static bool bootReport() {
  say("\n=== Kapselwerk bring-up v1 : boot report ===\n");
  say("Chip        %s rev %d, %d cores, %lu MHz\n", ESP.getChipModel(), ESP.getChipRevision(),
      ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
  uint64_t mac = ESP.getEfuseMac();
  say("MAC         %02X:%02X:%02X:%02X:%02X:%02X\n", (int)(mac & 0xFF), (int)(mac >> 8 & 0xFF),
      (int)(mac >> 16 & 0xFF), (int)(mac >> 24 & 0xFF), (int)(mac >> 32 & 0xFF),
      (int)(mac >> 40 & 0xFF));
  say("Software    Arduino-ESP32 %d.%d.%d, ESP-IDF %s\n", ESP_ARDUINO_VERSION_MAJOR,
      ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH, esp_get_idf_version());
  say("Reset       %s\n", resetReason());
  say("Pin plan    %s\n", KAPSEL_PLAN_B ? "Plan B" : "normal (brief §5)");

  uint32_t built = ESP.getFlashChipSize();
  uint32_t real = 0, id = 0;
  if (esp_flash_read_id(nullptr, &id) == ESP_OK) {
    uint8_t bits = id & 0xFF;
    if (bits >= 0x10 && bits <= 0x1F) real = 1ul << bits;
  }
  bool flashOk = real == 16u * 1024 * 1024;
  say("Flash       chip %lu MB (JEDEC id %06lX), firmware built for %lu MB, %lu MHz  %s\n",
      (unsigned long)(real >> 20), (unsigned long)id, (unsigned long)(built >> 20),
      (unsigned long)(ESP.getFlashChipSpeed() / 1000000), passFail(flashOk));

  uint32_t ps = ESP.getPsramSize();
  bool psOk = psramFound() && ps > 7u * 1024 * 1024;
  say("PSRAM       %s, %lu KB total, %lu KB free  %s\n", psramFound() ? "found" : "NOT FOUND",
      (unsigned long)(ps / 1024), (unsigned long)(ESP.getFreePsram() / 1024), passFail(psOk));
  say("RAM         %lu KB internal heap free\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  say("Firmware    %lu KB, %lu KB free for an OTA update\n", (unsigned long)(ESP.getSketchSize() / 1024),
      (unsigned long)(ESP.getFreeSketchSpace() / 1024));
  say("Chip temp   %.1f C (internal sensor; rough)\n", temperatureRead());
  say("Result      %s: expect 16 MB flash and 8 MB PSRAM (N16R8)\n", passFail(flashOk && psOk));
  return flashOk && psOk;
}

// Writes and reads back a pseudo-random pattern over the largest PSRAM block.
static bool psramTest(size_t limitBytes) {
  size_t n = ESP.getMaxAllocPsram();
  if (limitBytes && n > limitBytes) n = limitBytes;
  n &= ~(size_t)3;
  if (n == 0) {
    say("PSRAM test  no PSRAM to test  FAIL\n");
    return false;
  }
  uint32_t* p = (uint32_t*)ps_malloc(n);
  if (!p) {
    say("PSRAM test  could not allocate %u KB  FAIL\n", (unsigned)(n / 1024));
    return false;
  }
  size_t words = n / 4;
  uint32_t t0 = millis();
  uint32_t x = 0x1234567;
  for (size_t i = 0; i < words; i++) {
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    p[i] = x;
  }
  uint32_t t1 = millis();
  x = 0x1234567;
  size_t bad = 0;
  for (size_t i = 0; i < words; i++) {
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    if (p[i] != x) bad++;
  }
  uint32_t t2 = millis();
  free(p);
  float mb = n / 1048576.0f;
  say("PSRAM test  %.2f MB written and read back, %u bad words, write %.0f MB/s, read %.0f MB/s  %s\n",
      mb, (unsigned)bad, mb * 1000.0f / max(1ul, (unsigned long)(t1 - t0)),
      mb * 1000.0f / max(1ul, (unsigned long)(t2 - t1)), passFail(bad == 0));
  return bad == 0;
}

static void rgbLedTest() {
  say("RGB LED     GPIO %d: red, green, blue, off (1 s each). Watch the S3's small LED.\n",
      pins::kRgbLed);
  const uint8_t c[4][3] = {{40, 0, 0}, {0, 40, 0}, {0, 0, 40}, {0, 0, 0}};
  for (auto& k : c) {
    neopixelWrite(pins::kRgbLed, k[0], k[1], k[2]);
    delay(1000);
  }
  say("            Nothing lit? Type L to try GPIO %d (the other board revision).\n",
      pins::kRgbLedAlt);
}

static void rgbLedTestAlt() {
  say("RGB LED     GPIO %d: red, green, blue, off.\n", pins::kRgbLedAlt);
  const uint8_t c[4][3] = {{40, 0, 0}, {0, 40, 0}, {0, 0, 40}, {0, 0, 0}};
  for (auto& k : c) {
    neopixelWrite(pins::kRgbLedAlt, k[0], k[1], k[2]);
    delay(1000);
  }
}

// Pull-up / pull-down check on every GPIO the capsule uses, plus the spares.
// With nothing wired, every pin must read 1 with the pull-up and 0 with the
// pull-down. Then the board restarts, so every pin goes back to its job.
static void pinCheck() {
  struct P {
    int gpio;
    const char* use;
  };
  const P list[] = {
      {pins::kI2cSda, "I2C SDA"},       {pins::kI2cScl, "I2C SCL"},
      {pins::kServo, "servo"},          {pins::kKeyNext, "NEXT (encoder push)"},
      {pins::kKeyRadar, "RADAR"},       {pins::kScreenDc, "screen DC"},
      {pins::kScreenCs, "screen CS"},   {pins::kScreenMosi, "screen SDA/MOSI"},
      {pins::kScreenSck, "screen SCL/SCK"}, {pins::kScreenRst, "screen RST"},
      {pins::kI2sBclk, "amp BCLK"},     {pins::kI2sLrc, "amp LRC"},
      {pins::kI2sDin, "amp DIN"},       {pins::kScreenBl, "screen BL"},
      {pins::kEncClk, "encoder CLK"},   {pins::kEncDt, "encoder DT"},
#if !KAPSEL_PLAN_B
      {7, "spare"},  {8, "spare"},  {13, "spare"}, {15, "spare"},
      {41, "spare"}, {42, "spare"}, {47, "spare"},
#else
      {21, "spare"}, {39, "spare"}, {40, "spare"}, {2, "spare"},
      {41, "spare"}, {42, "spare"}, {47, "spare"},
#endif
  };
  say("\nPin check: each GPIO with its internal pull-up, then pull-down.\n");
  say("With nothing wired to it, a pin reads 1 then 0. Expected exceptions once wired:\n");
  say("I2C and encoder pins read 1/1 (the modules pull them up), the amp pins may read 0/0\n");
  say("(the MAX98357A's input pull-downs). Any other 'stuck' pin: check for a short on the board.\n\n");
  if (i2cStarted) {
    Wire.end();
    i2cStarted = false;
  }
  int stuck = 0;
  for (const P& p : list) {
    pinMode(p.gpio, INPUT_PULLUP);
    delay(3);
    int up = digitalRead(p.gpio);
    pinMode(p.gpio, INPUT_PULLDOWN);
    delay(3);
    int down = digitalRead(p.gpio);
    pinMode(p.gpio, INPUT);
    const char* verdict = (up == 1 && down == 0) ? "free, OK"
                          : (up == 1 && down == 1) ? "held HIGH by something"
                          : (up == 0 && down == 0) ? "held LOW by something"
                                                   : "odd (reads inverted)";
    if (!(up == 1 && down == 0)) stuck++;
    say("  GPIO %2d  %-20s  pull-up %d  pull-down %d   %s\n", p.gpio, p.use, up, down, verdict);
  }
  say("\n%d pin(s) not free. With nothing wired yet, 0 is a PASS.\n", stuck);
  say("Restarting in 3 s so every pin goes back to its job...\n");
  Serial.flush();
  delay(3000);
  ESP.restart();
}

// ---------------------------------------------------------------------------
// Step 4: I2C, OLED, light sensor
// ---------------------------------------------------------------------------
static void i2cScan() {
  i2cBegin();
  say("I2C scan on SDA %d / SCL %d:\n", pins::kI2cSda, pins::kI2cScl);
  int found = 0;
  for (uint8_t a = 1; a < 127; a++) {
    if (!i2cPresent(a)) continue;
    const char* name = a == 0x3C || a == 0x3D ? "OLED (SSD1306)"
                       : a == 0x23 || a == 0x5C ? "light sensor (BH1750)"
                                                : "unknown";
    say("  0x%02X  %s\n", a, name);
    found++;
  }
  bool hasOled = i2cPresent(pins::kOledAddr), hasBh = i2cPresent(pins::kBh1750Addr);
  say("  %d device(s). OLED at 0x3C: %s. Light sensor at 0x23: %s.\n", found,
      hasOled ? "yes" : "no", hasBh ? "yes" : "no");
  if (found == 0)
    say("  Nothing found: fine before step 4. After it, check SDA/SCL aren't swapped and 3V3/GND.\n");
}

static bool oledBegin() {
  i2cBegin();
  oledOk = i2cPresent(pins::kOledAddr) && oled.begin(pins::kOledAddr);
  return oledOk;
}

static void oledTest() {
  if (!oledBegin()) {
    say("OLED        not answering at 0x3C  FAIL (run i for a scan)\n");
    return;
  }
  oled.clear();
  oled.rect(0, 0, Oled::W, Oled::H);  // a frame on the outermost pixels
  oled.text(4, 3, "KAPSELWERK", 2);
  oled.text(4, 21, "OLED 128x32 OK", 1);
  oled.show();
  say("OLED        drawn: a frame round the edge, KAPSELWERK, 'OLED 128x32 OK'.\n");
  say("            Check all four edges of the frame show (the case window crops to 22.4 x 5.6 mm).\n");
}

static bool bhBegin() {
  i2cBegin();
  if (!i2cPresent(pins::kBh1750Addr)) return false;
  Wire.beginTransmission(pins::kBh1750Addr);
  Wire.write(0x01);  // power on
  Wire.endTransmission();
  Wire.beginTransmission(pins::kBh1750Addr);
  Wire.write(0x10);  // continuous, 1 lx resolution, 120 ms
  bhOk = Wire.endTransmission() == 0;
  return bhOk;
}

static float bhRead() {
  if (Wire.requestFrom((int)pins::kBh1750Addr, 2) != 2) return -1;
  uint16_t raw = (Wire.read() << 8) | Wire.read();
  return raw / 1.2f;
}

// ---------------------------------------------------------------------------
// Step 5: the round screen
// ---------------------------------------------------------------------------
static void backlightSet(int level) {
  backlight = constrain(level, 0, 255);
  pwm::write(pins::kScreenBl, pwm::kChBacklight, backlight);
}

static void lcdPattern() {
  const uint16_t black = 0, white = 0xFFFF, red = Gc9b72::rgb(255, 0, 0),
                 green = Gc9b72::rgb(0, 255, 0), blue = Gc9b72::rgb(0, 0, 255),
                 grey = Gc9b72::rgb(110, 110, 110), cream = Gc9b72::rgb(240, 225, 190);
  uint32_t t0 = millis();
  lcd.fill(black);
  lcd.fillCircle(180, 180, 179, grey);  // ring on the very edge: is it centred?
  lcd.fillCircle(180, 180, 171, black);
  lcd.fillRect(150, 24, 60, 40, red);    // top
  lcd.fillRect(296, 150, 40, 60, green); // right
  lcd.fillRect(150, 296, 60, 40, blue);  // bottom
  lcd.fillRect(24, 150, 40, 60, white);  // left
  lcd.text(180 - 3 * 6 * 4 / 2, 76, "TOP", 4, white);
  lcd.text(180 - 10 * 6 * 3 / 2, 150, "KAPSELWERK", 3, cream);
  char line[24];
  snprintf(line, sizeof(line), "ROT %d %s%s", lcd.rotation() * 90, lcd.bgr() ? "BGR" : "RGB",
           lcd.invert() ? " INV" : "");
  int w = strlen(line) * 6 * 2;
  lcd.text(180 - w / 2, 190, line, 2, white);
  // greyscale steps, to spot inverted colours
  for (int i = 0; i < 8; i++) {
    uint8_t v = i * 255 / 7;
    lcd.fillRect(100 + i * 20, 225, 20, 30, Gc9b72::rgb(v, v, v));
  }
  say("Screen      pattern drawn in %lu ms (rotation %d, %s%s).\n", (unsigned long)(millis() - t0),
      lcd.rotation() * 90, lcd.bgr() ? "BGR" : "RGB", lcd.invert() ? ", inverted" : "");
}

static void lcdStart() {
  if (!lcdStarted) {
    pwm::attach(pins::kScreenBl, pwm::kChBacklight, 5000, 8);
    pwm::write(pins::kScreenBl, pwm::kChBacklight, 0);
    lcd.begin(pins::kScreenSck, pins::kScreenMosi, pins::kScreenCs, pins::kScreenDc,
              pins::kScreenRst, 40000000);
    lcd.setRotation(1);  // 90 deg: upright with the pin tab right (bench, 30 Nov)
    lcdStarted = true;
  }
  lcdPattern();
  backlightSet(backlight);
  say("            Check: RED block at the top, GREEN right, BLUE bottom, WHITE left, 'TOP'\n");
  say("            reads upright with the pin tab to your right, the grey ring is even all\n");
  say("            round, and the grey steps go dark (left) to light (right).\n");
  say("            t = turn 90 deg, c = swap red/blue, n = invert, + / - = backlight.\n");
}

// Pushes a full frame from PSRAM at 40 MHz and 80 MHz and reports the rate.
static void lcdSpeedTest() {
  if (!lcdStarted) lcdStart();
  const size_t n = Gc9b72::W * Gc9b72::H * 2;
  uint8_t* f = (uint8_t*)ps_malloc(n);
  if (!f) {
    say("Speed test  no PSRAM frame buffer  FAIL\n");
    return;
  }
  for (int y = 0; y < Gc9b72::H; y++) {
    for (int x = 0; x < Gc9b72::W; x++) {
      uint16_t c = Gc9b72::rgb(x * 255 / 359, y * 255 / 359, 128);
      f[2 * (y * Gc9b72::W + x)] = c >> 8;
      f[2 * (y * Gc9b72::W + x) + 1] = c & 0xFF;
    }
  }
  for (uint32_t hz : {40000000u, 80000000u}) {
    lcd.setSpeed(hz);
    uint32_t t0 = millis();
    for (int i = 0; i < 10; i++) lcd.pushFrame(f);
    uint32_t ms = millis() - t0;
    say("Speed test  %lu MHz: %lu ms per full frame, %.1f frames/s\n", (unsigned long)(hz / 1000000),
        (unsigned long)(ms / 10), 10000.0f / max(1ul, (unsigned long)ms));
    delay(1500);
  }
  free(f);
  say("            The gradient (black top-left, red right, green down) should look clean at\n");
  say("            80 MHz too. Speckles or shifted lines at 80 = stay at 40. Back to 40 MHz now.\n");
  lcd.setSpeed(40000000);
  delay(1500);
  lcdPattern();
}

// ---------------------------------------------------------------------------
// Step 6: knobs
// ---------------------------------------------------------------------------
// Raw capture: every interrupt's time and pin levels, for diagnosing a knob.
constexpr int kCapMax = 600;
static volatile uint32_t capT[kCapMax];
static volatile uint8_t capS[kCapMax];
static volatile int capN = 0;
static volatile bool capOn = false;

// The interrupt only records the raw capture (K); decoding runs on a timer.
static void IRAM_ATTR encIsr() {
  if (!capOn || capN >= kCapMax) return;
  capT[capN] = micros();
  capS[capN] = (digitalRead(pins::kEncClk) << 1) | digitalRead(pins::kEncDt);
  capN++;
}

// Bench, 30 Nov: decoding straight from interrupts lost and gained clicks,
// because this module's contacts bounce for microseconds at a time. So both
// pins are sampled every 0.5 ms and a new state is accepted only after it
// reads the same twice in a row (1 ms stable).
static void encStep(uint8_t s);
static void encSample(void*) {
  static uint8_t last = 3, same = 0;
  uint8_t s = (digitalRead(pins::kEncClk) << 1) | digitalRead(pins::kEncDt);
  if (s == last) {
    if (same < 2) same++;
  } else {
    last = s;
    same = 1;
  }
  if (same == 2 && s != encState) encStep(s);
}

static void encStep(uint8_t s) {
  static const int8_t kQuad[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  uint8_t idx = (encState << 2) | s;
  if (s != encState && kQuad[idx] == 0) encBad++;
  encEdges += kQuad[idx];

  // Detent decoder (bench, 30 Nov: this KY-040 rests at CLK=1 DT=1 and runs
  // one full cycle per click, clockwise 11 -> 01 -> 00 -> 10 -> 11). A click
  // counts only when the knob comes back to rest after passing 00; direction
  // from the state it left rest by and, better, the one it returned from.
  // Bounce and missed states in between don't matter.
  if (s != encState) {
    if (encState == 3) encEntry = s;           // just left rest
    if (s == 0) encArmed = true;               // reached the middle
    if (s == 3) {                              // back at rest
      if (encArmed) {
        int8_t dir = encState == 2 ? 1 : encState == 1 ? -1
                   : encEntry == 1 ? 1 : encEntry == 2 ? -1 : 0;
        encDetents += dir;
      }
      encArmed = false;
    }
  }
  encState = s;
}

struct Key {
  Key(int p, const char* n) : pin(p), name(n) {}
  int pin;
  const char* name;
  bool down = false;  // debounced
  bool raw = false;
  uint32_t rawSince = 0, downAt = 0;
  // Returns +1 on press, -1 on release, 0 otherwise. 10 ms debounce.
  int poll(uint32_t now) {
    bool r = digitalRead(pin) == LOW;
    if (r != raw) {
      raw = r;
      rawSince = now;
    }
    if (raw != down && now - rawSince >= 10) {
      down = raw;
      if (down) downAt = now;
      return down ? 1 : -1;
    }
    return 0;
  }
};
static Key keyNext{pins::kKeyNext, "NEXT"};
static Key keyRadar{pins::kKeyRadar, "RADAR"};

static void knobsBegin() {
  pinMode(pins::kEncClk, INPUT_PULLUP);
  pinMode(pins::kEncDt, INPUT_PULLUP);
  pinMode(pins::kKeyNext, INPUT_PULLUP);
  pinMode(pins::kKeyRadar, INPUT_PULLUP);
  encState = (digitalRead(pins::kEncClk) << 1) | digitalRead(pins::kEncDt);
  attachInterrupt(pins::kEncClk, encIsr, CHANGE);
  attachInterrupt(pins::kEncDt, encIsr, CHANGE);
  static esp_timer_handle_t t;
  esp_timer_create_args_t a = {};
  a.callback = encSample;
  a.name = "enc";
  esp_timer_create(&a, &t);
  esp_timer_start_periodic(t, 500);
}

// Records every encoder interrupt for 4 s, then prints the timeline.
static void encCapture() {
  say("Capture     turn the knob ONE click now (4 s)...\n");
  capN = 0;
  capOn = true;
  uint32_t t0 = micros();
  delay(4000);
  capOn = false;
  int n = capN;
  say("Capture     %d interrupts. time since start (us), gap (us), CLK DT:\n", n);
  uint32_t prev = t0;
  int shown = 0;
  for (int i = 0; i < n; i++) {
    uint32_t gap = capT[i] - prev;
    // print everything up to 200 lines, then only slow gaps
    if (shown < 200 || gap > 2000) {
      say("  %8lu  %8lu   %d %d\n", (unsigned long)(capT[i] - t0), (unsigned long)gap, capS[i] >> 1,
          capS[i] & 1);
      shown++;
    }
    prev = capT[i];
  }
  if (n) {
    say("Capture     first to last interrupt: %lu ms. CLK now %d, DT now %d.\n",
        (unsigned long)((capT[n - 1] - capT[0]) / 1000), digitalRead(pins::kEncClk),
        digitalRead(pins::kEncDt));
  } else {
    say("Capture     no interrupts at all.\n");
  }
}

static int32_t floorDiv(int32_t a, int32_t b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

static int32_t knobPos() {
  noInterrupts();
  int32_t e = encEdges, d = encDetents;
  interrupts();
  // 4 = the detent decoder (one full cycle per click); 2 = half-cycle encoders
  return edgesPerDetent == 4 ? d : floorDiv(e, 2);
}

static void knobsOled(int32_t pos) {
  if (!oledOk) return;
  char a[24], b[32];
  snprintf(a, sizeof(a), "POS %ld", (long)pos);
  snprintf(b, sizeof(b), "NEXT %s  RADAR %s", keyNext.down ? "DN" : "up", keyRadar.down ? "DN" : "up");
  oledMessage(a, b);
}

// ---------------------------------------------------------------------------
// Step 7: servo and speaker
// ---------------------------------------------------------------------------
static void servoUs(int us) {
  if (!servoOn) {
    pwm::attach(pins::kServo, pwm::kChServo, 50, 14);
    servoOn = true;
  }
  us = constrain(us, 500, 2500);
  pwm::write(pins::kServo, pwm::kChServo, (uint32_t)us * 16384 / 20000);
}

static void servoOff() {
  if (servoOn) {
    pwm::write(pins::kServo, pwm::kChServo, 0);  // no pulses: the SG90 goes limp and quiet
    pwm::detach(pins::kServo);
    servoOn = false;
  }
  servoHeld = -1;
}

static int servoUsFor(float value) { return servoUs0 + (int)((servoUs100 - servoUs0) * value / 100.0f); }

static void servoHold(int value) {
  servoHeld = value;
  servoUs(servoUsFor(value));
  say("Servo       holding %d (%d us). [ and ] nudge it 10 us, w releases.\n", value, servoUsFor(value));
}

static void servoSweep() {
  say("Servo       needle OFF for this. 0 -> 100 -> 0 over 4 s, then parks at 0.\n");
  for (int v = 0; v <= 100; v++) {
    servoUs(servoUsFor(v));
    delay(20);
  }
  delay(400);
  for (int v = 100; v >= 0; v--) {
    servoUs(servoUsFor(v));
    delay(20);
  }
  delay(600);
  servoOff();
  say("            Parked at 0 and released. 0 sat at %d us, 100 at %d us.\n", servoUs0, servoUs100);
  say("            Check it swung about 120 deg and came back to the same spot.\n");
}

static void servoNudge(int d) {
  if (servoHeld == 0) servoUs0 += d;
  else if (servoHeld == 100) servoUs100 += d;
  else {
    say("Servo       hold 0 or 100 first (keys 0 / 1), then nudge.\n");
    return;
  }
  servoUs(servoUsFor(servoHeld));
  say("Servo       gauge_us_0 = %d, gauge_us_100 = %d (note these for the settings)\n", servoUs0,
      servoUs100);
}

// MAX98357A over I²S (legacy IDF driver: present in core 2.x and 3.x).
// With no clock running the amp shuts itself down, so it is silent at boot
// and between tests; the driver is uninstalled after each test for that.
static constexpr int kRate = 22050;

static bool i2sStart() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = kRate;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 6;
  c.dma_buf_len = 256;
  c.tx_desc_auto_clear = true;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = pins::kI2sBclk;
  p.ws_io_num = pins::kI2sLrc;
  p.data_out_num = pins::kI2sDin;
  p.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) != ESP_OK) return false;
  if (i2s_set_pin(I2S_NUM_0, &p) != ESP_OK) return false;
  i2s_zero_dma_buffer(I2S_NUM_0);
  return true;
}

static void i2sStop() {
  i2s_zero_dma_buffer(I2S_NUM_0);
  delay(30);
  i2s_driver_uninstall(I2S_NUM_0);
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);  // no clock: the amp stays shut down
}

// One sine note, soft (volume 0..1), with 5 ms fades so it doesn't click.
static void i2sNote(float hz, uint32_t ms, float volume) {
  const int n = kRate * ms / 1000, fade = kRate / 200;
  int16_t buf[2 * 128];
  float ph = 0, step = 2 * PI * hz / kRate;
  for (int i = 0; i < n;) {
    int k = 0;
    for (; k < 128 && i < n; k++, i++) {
      float env = 1.0f;
      if (i < fade) env = (float)i / fade;
      if (n - i < fade) env = (float)(n - i) / fade;
      int16_t v = (int16_t)(sinf(ph) * 32767 * volume * env);
      ph += step;
      if (ph > 2 * PI) ph -= 2 * PI;
      buf[2 * k] = v;
      buf[2 * k + 1] = v;
    }
    size_t w;
    i2s_write(I2S_NUM_0, buf, k * 4, &w, portMAX_DELAY);
  }
}

static void speakerScale() {
  if (!i2sStart()) {
    say("Speaker     I2S driver failed to start  FAIL\n");
    return;
  }
  // C major, C5 (523 Hz) to C6 (1047 Hz), quietly
  static const uint16_t notes[] = {523, 587, 659, 698, 784, 880, 988, 1047};
  say("Speaker     soft C major scale, C5 to C6 (523-1047 Hz), at 15%% volume.\n");
  for (uint16_t f : notes) i2sNote(f, 220, 0.15f);
  i2sNote(0, 100, 0);
  i2sStop();
  say("            Check: 8 clean rising notes, no crackle, silent after (no hiss or pop).\n");
  say("            Too loud: GAIN to VIN gives 6 dB instead of 9. Nothing: VIN on 5V, OUT+/- on the speaker.\n");
}

static void speakerBeep() {
  if (!i2sStart()) {
    say("Speaker     I2S driver failed to start  FAIL\n");
    return;
  }
  i2sNote(1000, 200, 0.15f);
  i2sNote(0, 100, 0);
  i2sStop();
  say("Speaker     1 kHz beep\n");
}

// ---------------------------------------------------------------------------
// The menu
// ---------------------------------------------------------------------------
static void help() {
  say("\nKapselwerk bring-up v1. Type a key (Enter optional). Wiring chart §6 steps:\n");
  say(" Step 1, S3 alone   r boot report   m PSRAM test (all 8 MB)   l / L on-board RGB LED\n");
  say("                    p pin check (nothing wired; restarts after)\n");
  say(" Step 3, power      r again: the S3 still boots; measure the rails with a meter\n");
  say(" Step 4, I2C        i scan   o OLED test   O all pixels on   x live lux (q stops)\n");
  say(" Step 5, screen     s pattern   t turn 90   c red/blue   n invert   + - backlight\n");
  say("                    f frame speed at 40 and 80 MHz\n");
  say(" Step 6, knobs      k live knobs (q stops)   e edges per detent (4 or 2)\n");
  say("                    K raw capture of one click (timestamps)\n");
  say(" Step 7, servo      v sweep and park (needle off!)   0 5 1 hold 0/50/100\n");
  say("                    [ ] nudge the held end by 10 us   w release\n");
  say("         speaker    z scale   b beep\n");
  say(" Any time           a automatic checks   h this list\n\n");
}

static void autoChecks() {
  say("\n=== automatic checks ===\n");
  bool ok = bootReport();
  ok = psramTest(0) && ok;
  i2cScan();
  if (!oledOk) oledBegin();
  if (oledOk) oledTest();
  if (bhBegin()) {
    delay(180);
    say("Light       %.1f lux\n", bhRead());
  }
  say("=== chip %s. I2C parts are reported above if they're wired yet. ===\n\n",
      ok ? "PASS" : "FAIL");
}

static void command(char c) {
  switch (c) {
    case 'h': case '?': help(); break;
    case 'r': bootReport(); break;
    case 'm': psramTest(0); break;
    case 'l': rgbLedTest(); break;
    case 'L': rgbLedTestAlt(); break;
    case 'p': pinCheck(); break;
    case 'a': autoChecks(); break;
    case 'i': i2cScan(); break;
    case 'I': {
      // Same scan with SDA and SCL exchanged: finds parts wired the wrong way round.
      if (i2cStarted) Wire.end();
      Wire.begin(pins::kI2cScl, pins::kI2cSda, 100000);
      Wire.setTimeOut(20);
      say("I2C scan with SDA and SCL SWAPPED (SDA on GPIO %d, SCL on GPIO %d):\n", pins::kI2cScl,
          pins::kI2cSda);
      int found = 0;
      for (uint8_t a = 1; a < 127; a++) {
        if (i2cPresent(a)) {
          say("  0x%02X answers: this part's SDA and SCL wires are swapped\n", a);
          found++;
        }
      }
      if (!found) say("  nothing either way round\n");
      Wire.end();
      i2cStarted = false;
      i2cBegin();
      break;
    }
    case 'o': oledTest(); break;
    case 'O':
      if (!oledBegin()) {
        say("OLED        not answering at 0x3C  FAIL\n");
        break;
      }
      oled.contrast(0xFF);
      say("OLED        every pixel on, full contrast, for 5 s: %s\n",
          oled.allOn(true) ? "command accepted" : "command FAILED");
      delay(5000);
      oled.allOn(false);
      say("            Back to normal. Fully lit = the panel works. Still blank = the panel or its supply is damaged.\n");
      break;
    case 'x':
      if (!bhBegin()) {
        say("Light       not answering at 0x23  FAIL (run i for a scan)\n");
        break;
      }
      say("Light       live lux every 0.5 s. Cover it, then shine a light. q stops.\n");
      live = Live::Lux;
      break;
    case 's': lcdStart(); break;
    case 't':
      if (!lcdStarted) { lcdStart(); break; }
      lcd.setRotation(lcd.rotation() + 1);
      lcdPattern();
      break;
    case 'c':
      if (!lcdStarted) { lcdStart(); break; }
      lcd.setBgr(!lcd.bgr());
      lcdPattern();
      break;
    case 'n':
      if (!lcdStarted) { lcdStart(); break; }
      lcd.setInvert(!lcd.invert());
      lcdPattern();
      break;
    case '+': case '=':
      if (!lcdStarted) { lcdStart(); break; }
      backlightSet(backlight + 32);
      say("Backlight   %d / 255\n", backlight);
      break;
    case '-':
      if (!lcdStarted) { lcdStart(); break; }
      backlightSet(backlight - 32);
      say("Backlight   %d / 255\n", backlight);
      break;
    case 'f': lcdSpeedTest(); break;
    case 'k':
      say("Knobs       turn NEXT, press it, press RADAR. Each event prints. q stops.\n");
      say("            Expect one step per click of the knob, clockwise = +.\n");
      if (!oledOk) oledBegin();
      knobsOled(knobPos());
      live = Live::Knobs;
      break;
    case 'K': encCapture(); break;
    case 'e':
      edgesPerDetent = edgesPerDetent == 4 ? 2 : 4;
      say("Encoder     %d edges per detent now\n", edgesPerDetent);
      break;
    case 'v': servoSweep(); break;
    case '0': servoHold(0); break;
    case '5': servoHold(50); break;
    case '1': servoHold(100); break;
    case '[': servoNudge(-10); break;
    case ']': servoNudge(10); break;
    case 'w': servoOff(); say("Servo       released\n"); break;
    case 'z': speakerScale(); break;
    case 'b': speakerBeep(); break;
    case 'q':
      if (live != Live::None) say("Stopped.\n");
      live = Live::None;
      break;
    case '\r': case '\n': case ' ': break;
    default: say("'%c'? Type h for the list.\n", c); break;
  }
}

// ---------------------------------------------------------------------------
void setup() {
  // Silent at boot: no I²S clock, so the amp stays shut down.
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);
  // Backlight off until the screen is initialised.
  pinMode(pins::kScreenBl, OUTPUT);
  digitalWrite(pins::kScreenBl, LOW);

  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 1500) delay(10);
  delay(300);

  bootReport();
  knobsBegin();
  i2cBegin();
  if (oledBegin()) oledMessage("KAPSELWERK", "bring-up v1  h=help");
  neopixelWrite(pins::kRgbLed, 0, 12, 0);  // dim green: alive
  // Screen on from boot, upright, so a restart never looks like a dead screen.
  // Harmless if no screen is wired (SPI has no reply to wait for).
  lcdStart();
  help();
}

void loop() {
  static uint32_t lastLive = 0;
  static int32_t lastPos = 0;
  static bool posInit = false;
  uint32_t now = millis();

  while (Serial.available()) command((char)Serial.read());

  int n = keyNext.poll(now), r = keyRadar.poll(now);
  int32_t pos = knobPos();
  if (!posInit) {
    lastPos = pos;
    posInit = true;
  }

  if (live == Live::Knobs) {
    bool changed = false;
    if (pos != lastPos) {
      noInterrupts();
      int32_t e = encEdges;
      uint32_t bad = encBad;
      interrupts();
      say("  NEXT turn %+ld  -> position %ld   (raw edges %ld, bad transitions %lu)\n",
          (long)(pos - lastPos), (long)pos, (long)e, (unsigned long)bad);
      changed = true;
    }
    for (Key* k : {&keyNext, &keyRadar}) {
      int ev = k == &keyNext ? n : r;
      if (ev > 0) say("  %s pressed\n", k->name);
      if (ev < 0) say("  %s released after %lu ms%s\n", k->name, (unsigned long)(now - k->downAt),
                      now - k->downAt >= 1500 ? "  (a long press)" : "");
      if (ev) changed = true;
    }
    if (changed) knobsOled(pos);
  }
  lastPos = pos;

  if (live == Live::Lux && now - lastLive >= 500) {
    lastLive = now;
    float lx = bhRead();
    say("  %.1f lux\n", lx);
    if (oledOk) {
      char a[16];
      snprintf(a, sizeof(a), "%.0f LUX", lx);
      oledMessage(a, "light sensor, q stops");
    }
  }

  delay(1);
}
