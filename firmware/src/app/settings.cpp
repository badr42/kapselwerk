#include "settings.h"

#include <ArduinoJson.h>
#include <Preferences.h>

namespace settings {
namespace {
ScreenCfg list[screens::kCount];
int count = 0;
Countdown cd = {"HOLIDAY", "2027-01-01"};
Ticker tks[kMaxTickers];
int tkCount = 0;
SemaphoreHandle_t tkLock;
Radar rd;

void copyStr(char* dst, size_t n, const char* src, bool upper) {
  size_t i = 0;
  for (; src && src[i] && i + 1 < n; i++) dst[i] = upper ? toupper((unsigned char)src[i]) : src[i];
  dst[i] = 0;
}

void defaults() {
  count = 0;
  for (int i = 0; i < screens::kCount; i++) list[count++] = {(screens::Id)i, true, 20};
}

// Stored as bytes: per screen id, enabled, seconds (2 bytes).
void save() {
  uint8_t b[screens::kCount * 4];
  for (int i = 0; i < count; i++) {
    b[i * 4] = list[i].id;
    b[i * 4 + 1] = list[i].enabled;
    b[i * 4 + 2] = list[i].seconds >> 8;
    b[i * 4 + 3] = list[i].seconds & 0xFF;
  }
  Preferences p;
  p.begin("screens", false);
  p.putBytes("list", b, count * 4);
  p.end();
}
}  // namespace

void begin() {
  tkLock = xSemaphoreCreateMutex();
  {
    Preferences p;
    p.begin("misc", true);
    String c = p.getString("countdown", "");
    String t = p.getString("tickers", "");
    String r = p.getString("radar", "");
    p.end();
    JsonDocument d;
    if (r.length() && !deserializeJson(d, r)) {
      rd.home = d["home"] | true;
      rd.lat = d["lat"] | 0.0f;
      rd.lon = d["lon"] | 0.0f;
      rd.radiusNm = constrain((int)(d["radius_nm"] | 20), 2, 150);
    }
    if (c.length() && !deserializeJson(d, c)) {
      copyStr(cd.label, sizeof(cd.label), d["label"] | "", true);
      copyStr(cd.date, sizeof(cd.date), d["date"] | "", false);
    }
    if (t.length() && !deserializeJson(d, t) && d.is<JsonArray>()) {
      tkCount = 0;
      for (JsonObject o : d.as<JsonArray>()) {
        if (tkCount >= kMaxTickers) break;
        copyStr(tks[tkCount].symbol, sizeof(tks[0].symbol), o["symbol"] | "", true);
        copyStr(tks[tkCount].label, sizeof(tks[0].label), o["label"] | "", true);
        if (tks[tkCount].symbol[0]) tkCount++;
      }
    } else {
      // Pultwerk01's defaults
      copyStr(tks[0].symbol, sizeof(tks[0].symbol), "AAPL", true);
      copyStr(tks[0].label, sizeof(tks[0].label), "AAPL", true);
      copyStr(tks[1].symbol, sizeof(tks[1].symbol), "2222.SR", true);
      copyStr(tks[1].label, sizeof(tks[1].label), "ARAMCO", true);
      tkCount = 2;
    }
  }
  defaults();
  Preferences p;
  p.begin("screens", true);
  uint8_t b[screens::kCount * 4];
  size_t n = p.getBytesLength("list");
  if (n && n <= sizeof(b) && n % 4 == 0) {
    p.getBytes("list", b, n);
    ScreenCfg in[screens::kCount];
    for (size_t i = 0; i < n / 4; i++)
      in[i] = {(screens::Id)b[i * 4], b[i * 4 + 1] != 0, (uint16_t)((b[i * 4 + 2] << 8) | b[i * 4 + 3])};
    p.end();
    setScreens(in, n / 4);  // validates, and adds screens new in this version
    return;
  }
  p.end();
}

Countdown countdown() { return cd; }

void setCountdown(const char* label, const char* date) {
  copyStr(cd.label, sizeof(cd.label), label, true);
  copyStr(cd.date, sizeof(cd.date), date, false);
  JsonDocument d;
  d["label"] = cd.label;
  d["date"] = cd.date;
  String s;
  serializeJson(d, s);
  Preferences p;
  p.begin("misc", false);
  p.putString("countdown", s);
  p.end();
}

int tickers(Ticker* out) {
  xSemaphoreTake(tkLock, portMAX_DELAY);
  int n = tkCount;
  memcpy(out, tks, sizeof(Ticker) * n);
  xSemaphoreGive(tkLock);
  return n;
}

void setTickers(const Ticker* in, int n) {
  Ticker clean[kMaxTickers];
  int m = 0;
  for (int i = 0; i < n && m < kMaxTickers; i++) {
    copyStr(clean[m].symbol, sizeof(clean[0].symbol), in[i].symbol, true);
    copyStr(clean[m].label, sizeof(clean[0].label), in[i].label[0] ? in[i].label : in[i].symbol, true);
    if (clean[m].symbol[0]) m++;
  }
  xSemaphoreTake(tkLock, portMAX_DELAY);
  memcpy(tks, clean, sizeof(Ticker) * m);
  tkCount = m;
  xSemaphoreGive(tkLock);
  JsonDocument d;
  JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < m; i++) {
    JsonObject o = a.add<JsonObject>();
    o["symbol"] = clean[i].symbol;
    o["label"] = clean[i].label;
  }
  String s;
  serializeJson(d, s);
  Preferences p;
  p.begin("misc", false);
  p.putString("tickers", s);
  p.end();
}

Radar radar() {
  xSemaphoreTake(tkLock, portMAX_DELAY);
  Radar r = rd;
  xSemaphoreGive(tkLock);
  return r;
}

void setRadar(const Radar& in) {
  Radar r = in;
  r.radiusNm = constrain(r.radiusNm, 2, 150);
  if (!(r.lat >= -90 && r.lat <= 90 && r.lon >= -180 && r.lon <= 180)) r.home = true;
  xSemaphoreTake(tkLock, portMAX_DELAY);
  rd = r;
  xSemaphoreGive(tkLock);
  JsonDocument d;
  d["home"] = r.home;
  d["lat"] = r.lat;
  d["lon"] = r.lon;
  d["radius_nm"] = r.radiusNm;
  String s;
  serializeJson(d, s);
  Preferences p;
  p.begin("misc", false);
  p.putString("radar", s);
  p.end();
}

int screenCount() { return count; }
const ScreenCfg& screen(int i) { return list[i]; }

int indexOf(screens::Id id) {
  for (int i = 0; i < count; i++)
    if (list[i].id == id) return i;
  return -1;
}

void setScreens(const ScreenCfg* in, int n) {
  bool seen[screens::kCount] = {};
  ScreenCfg out[screens::kCount];
  int m = 0;
  for (int i = 0; i < n && m < screens::kCount; i++) {
    int id = in[i].id;
    if (id < 0 || id >= screens::kCount || seen[id]) continue;
    seen[id] = true;
    out[m++] = {in[i].id, in[i].enabled || in[i].id == screens::Clock,
                (uint16_t)constrain((int)in[i].seconds, 3, 600)};
  }
  for (int id = 0; id < screens::kCount; id++)
    if (!seen[id]) out[m++] = {(screens::Id)id, true, 20};  // new in this version: joins the rotation
  memcpy(list, out, sizeof(out));
  count = m;
  save();
}
}  // namespace settings
