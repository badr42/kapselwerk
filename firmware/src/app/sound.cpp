#include "sound.h"

#include <driver/i2s.h>

#include "pins.h"

namespace sound {
namespace {
constexpr int kRate = 22050;

enum Voice : uint8_t { Sine, Chip, Square };
struct Note {
  float hz, dur, gap;  // seconds
  Voice voice;
};

// The alarm (Badr, 3 Dec: retro, like a digital alarm clock): a square-wave
// beep at 2 kHz, 75 ms on and 65 ms off, in groups.
constexpr float kBeepHz = 2000, kBeepOn = 0.075f, kBeepOff = 0.065f;
const Note kBeep = {kBeepHz, kBeepOn, kBeepOff, Square};  // one beep and the gap after it
const Note kChime[] = {{523.25f, 0.22f, 0, Sine}, {659.25f, 0.22f, 0, Sine},
                       {783.99f, 0.22f, 0, Sine}, {1046.5f, 0.55f, 0, Sine}};
const Note kKey[] = {{1900, 0.018f, 0, Sine}};
const Note kBoot[] = {{392, 0.07f, 0, Chip},  {523, 0.07f, 0, Chip},     {659, 0.07f, 0, Chip}, {784, 0.07f, 0, Chip},
                      {1047, 0.08f, 0.05f, Chip}, {784, 0.07f, 0, Chip}, {1047, 0.38f, 0, Chip}};

struct Req {
  int pattern;  // -1 = alarm loop
  int volume;
};
QueueHandle_t q;
volatile bool alarmOn = false, playing = false;
bool installed = false;

void install() {
  if (installed) return;
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = kRate;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;  // the amp mixes L and R (SD open)
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 8;
  c.dma_buf_len = 256;
  c.tx_desc_auto_clear = true;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = pins::kI2sBclk;
  p.ws_io_num = pins::kI2sLrc;
  p.data_out_num = pins::kI2sDin;
  p.data_in_num = I2S_PIN_NO_CHANGE;
  installed = i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) == ESP_OK && i2s_set_pin(I2S_NUM_0, &p) == ESP_OK;
  if (installed) i2s_zero_dma_buffer(I2S_NUM_0);
}

void uninstall() {
  if (!installed) return;
  i2s_zero_dma_buffer(I2S_NUM_0);
  delay(40);
  i2s_driver_uninstall(I2S_NUM_0);
  installed = false;
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);  // no clock: the amp shuts itself down
}

void writeFrames(const int16_t* mono, int n) {
  static int16_t st[2 * 256];
  for (int i = 0; i < n;) {
    int k = 0;
    for (; k < 256 && i < n; k++, i++) st[2 * k] = st[2 * k + 1] = mono[i];
    size_t w;
    i2s_write(I2S_NUM_0, st, k * 4, &w, portMAX_DELAY);
  }
}

void silence(float sec) {
  static int16_t z[256] = {};
  int n = (int)(kRate * sec);
  while (n > 0) {
    int k = min(n, 256);
    writeFrames(z, k);
    n -= k;
  }
}

// Pultwerk01's _tone for one note, streamed in blocks.
void note(const Note& nt, float vol) {
  const int n = (int)(kRate * nt.dur);
  // a beep switches on and off crisply; the tunes keep Pultwerk01's soft edges
  const bool crisp = nt.voice == Square;
  const int att = max(1, (int)(kRate * (crisp ? 0.002f : 0.008f)));
  const int rel = max(1, (int)(kRate * (crisp ? 0.006f : min(0.08f, nt.dur / 2))));
  const float w = TWO_PI * nt.hz / kRate;
  const int harmonics = min(10, (int)(kRate / 2 / nt.hz));
  static int16_t buf[256];
  for (int i = 0; i < n;) {
    int k = 0;
    for (; k < 256 && i < n; k++, i++) {
      float env = min(1.0f, min((float)i / att, (float)(n - i) / rel));
      float ph = w * i, s;
      if (nt.voice == Chip) {  // 25 % pulse, harmonics kept under Nyquist
        s = 0;
        for (int h = 1; h <= harmonics; h++) s += 2 / (h * PI) * sinf(h * PI * 0.25f) * cosf(h * ph);
      } else if (nt.voice == Square) {  // 50 % square: odd harmonics under Nyquist
        s = 0;
        for (int h = 1; h <= harmonics; h += 2) s += 4 / (h * PI) * sinf(h * ph);
        s *= 0.7f;  // a square is louder than a sine at the same peak
      } else {
        s = sinf(ph) * 0.8f + sinf(2 * ph) * 0.15f;
      }
      buf[k] = (int16_t)(s * env * vol * 32000);
    }
    writeFrames(buf, k);
  }
  if (nt.gap > 0) silence(nt.gap);
}

float curve(int volume) { return powf(constrain(volume, 1, 100) / 100.0f, 1.6f); }

void playNotes(const Note* ns, int n, float vol) {
  for (int i = 0; i < n; i++) note(ns[i], vol);
}

void task(void*) {
  Req r;
  for (;;) {
    if (xQueueReceive(q, &r, pdMS_TO_TICKS(1000)) != pdTRUE) {
      if (!alarmOn) uninstall();  // a second of nothing: let the amp sleep
      continue;
    }
    playing = true;
    install();
    silence(0.06f);  // Pultwerk01's 60 ms lead-in hides the amp's start click
    if (r.pattern < 0) {
      // a digital alarm clock: beep-beep, then beep-beep-beep-beep, then the
      // same with shorter pauses; the volume rises from a quarter to all of
      // it over the first minute
      uint32_t t0 = millis();
      while (alarmOn) {
        uint32_t el = millis() - t0;
        float ramp = min(1.0f, 0.25f + 0.75f * el / 60000.0f);
        int beeps = el < 20000 ? 2 : 4;
        int pauseTenths = el < 40000 ? 7 : 3;  // 0.7 s, then 0.3 s
        for (int i = 0; i < beeps && alarmOn; i++) note(kBeep, curve(r.volume) * ramp);
        for (int i = 0; i < pauseTenths && alarmOn; i++) silence(0.1f);  // stoppable
      }
    } else {
      float v = curve(r.volume);
      if (r.pattern == Retro)
        for (int g = 0; g < 2; g++) {  // two groups of four, as it rings after 20 s
          for (int i = 0; i < 4; i++) note(kBeep, v);
          if (!g) silence(0.7f);
        }
      else if (r.pattern == Chime) playNotes(kChime, 4, v);
      else if (r.pattern == Key) playNotes(kKey, 1, v);
      else if (r.pattern == Boot) playNotes(kBoot, 7, v);
    }
    silence(0.06f);
    playing = false;
  }
}
}  // namespace

void begin() {
  pinMode(pins::kI2sBclk, OUTPUT);
  digitalWrite(pins::kI2sBclk, LOW);
  q = xQueueCreate(4, sizeof(Req));
  xTaskCreatePinnedToCore(task, "sound", 6144, nullptr, 2, nullptr, 0);
}

void play(Pattern p, int volume) {
  Req r = {p, volume};
  xQueueSend(q, &r, 0);
}

void startAlarm(int volume) {
  if (alarmOn) return;
  alarmOn = true;
  Req r = {-1, volume};
  xQueueSend(q, &r, 0);
}

void stopAlarm() { alarmOn = false; }
bool busy() { return playing || alarmOn; }
}  // namespace sound
