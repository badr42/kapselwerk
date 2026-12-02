#include "data.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "settings.h"
#include "tls_roots.h"
#include "version.h"

namespace data {
namespace {
SemaphoreHandle_t lock;
Weather w;
Air a;
Prayer pr;
Quote quotes[settings::kMaxTickers];

bool getJson(const String& url, JsonDocument& doc) {
  WiFiClientSecure tls;
  tls.setCACert(kTlsRoots);
  HTTPClient http;
  if (!http.begin(tls, url)) return false;
  http.setUserAgent(String("Kapselwerk/") + fwVersion());
  http.setTimeout(15000);
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    DeserializationError e = deserializeJson(doc, http.getString());
    ok = !e;
    if (e) Serial.printf("JSON error from %s: %s\n", url.c_str(), e.c_str());
  } else {
    Serial.printf("GET %s -> %d\n", url.c_str(), code);
  }
  http.end();
  return ok;
}

// "2026-12-02T06:32" in local time -> epoch
time_t parseLocal(const char* s) {
  if (!s) return 0;
  struct tm t = {};
  if (sscanf(s, "%d-%d-%dT%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min) < 3) return 0;
  t.tm_year -= 1900;
  t.tm_mon -= 1;
  t.tm_isdst = -1;
  return mktime(&t);
}

bool fetchWeather() {
  char url[400];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,weather_code,is_day,wind_speed_10m,wind_direction_10m,uv_index"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,uv_index_max"
           "&timezone=auto&forecast_days=4",
           kLat, kLon);
  JsonDocument doc;
  if (!getJson(url, doc)) return false;
  JsonObject c = doc["current"], d = doc["daily"];
  if (c.isNull() || d.isNull()) return false;
  Weather n;
  n.ok = true;
  n.at = time(nullptr);
  n.temp = c["temperature_2m"] | 0.0f;
  n.humidity = c["relative_humidity_2m"] | 0.0f;
  n.code = c["weather_code"] | 0;
  n.isDay = (c["is_day"] | 1) != 0;
  n.wind = c["wind_speed_10m"] | 0.0f;
  n.windDir = c["wind_direction_10m"] | 0.0f;
  n.uv = c["uv_index"] | 0.0f;
  n.uvMax = d["uv_index_max"][0] | 0.0f;
  n.hi = d["temperature_2m_max"][0] | 0.0f;
  n.lo = d["temperature_2m_min"][0] | 0.0f;
  for (int i = 0; i < 2; i++) {
    n.sunrise[i] = parseLocal(d["sunrise"][i]);
    n.sunset[i] = parseLocal(d["sunset"][i]);
  }
  JsonArray days = d["time"];
  n.days = 0;
  for (int i = 1; i < (int)days.size() && n.days < 3; i++) {
    time_t t = parseLocal(days[i]);
    struct tm lt;
    localtime_r(&t, &lt);
    n.forecast[n.days++] = {lt.tm_wday, d["weather_code"][i] | 0, d["temperature_2m_max"][i] | 0.0f,
                            d["temperature_2m_min"][i] | 0.0f};
  }
  xSemaphoreTake(lock, portMAX_DELAY);
  w = n;
  xSemaphoreGive(lock);
  Serial.printf("Weather: %.1f C, code %d\n", n.temp, n.code);
  return true;
}

bool fetchAir() {
  char url[300];
  snprintf(url, sizeof(url),
           "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
           "&current=european_aqi,pm2_5,pm10&timezone=auto",
           kLat, kLon);
  JsonDocument doc;
  if (!getJson(url, doc)) return false;
  JsonObject c = doc["current"];
  if (c.isNull()) return false;
  Air n;
  n.ok = true;
  n.at = time(nullptr);
  n.aqi = c["european_aqi"] | 0.0f;
  n.pm25 = c["pm2_5"] | 0.0f;
  n.pm10 = c["pm10"] | 0.0f;
  xSemaphoreTake(lock, portMAX_DELAY);
  a = n;
  xSemaphoreGive(lock);
  Serial.printf("Air: AQI %.0f\n", n.aqi);
  return true;
}

// aladhan.com timings for one day: fills at[slot] and, for today, the Hijri date.
bool fetchPrayerDay(time_t day, int slot, Prayer& n) {
  struct tm t;
  localtime_r(&day, &t);
  char url[260];
  snprintf(url, sizeof(url),
           "https://api.aladhan.com/v1/timings/%02d-%02d-%04d?latitude=%.4f&longitude=%.4f&method=4&calendarMethod=UAQ",
           t.tm_mday, t.tm_mon + 1, t.tm_year + 1900, kLat, kLon);
  JsonDocument doc;
  if (!getJson(url, doc)) return false;
  JsonObject tm_ = doc["data"]["timings"];
  if (tm_.isNull()) return false;
  for (int i = 0; i < kPrayers; i++) {
    const char* s = tm_[kPrayerNames[i]];  // "05:12" or "05:12 (+03)"
    int hh, mm;
    if (!s || sscanf(s, "%d:%d", &hh, &mm) != 2) return false;
    struct tm x = t;
    x.tm_hour = hh;
    x.tm_min = mm;
    x.tm_sec = 0;
    x.tm_isdst = -1;
    n.at[slot][i] = mktime(&x);
  }
  if (slot == 0) {
    JsonObject h = doc["data"]["date"]["hijri"];
    n.hDay = atoi(h["day"] | "0");
    n.hMonth = h["month"]["number"] | 0;
    n.hYear = atoi(h["year"] | "0");
  }
  return true;
}

bool fetchPrayer() {
  time_t now = time(nullptr);
  Prayer n;
  if (!fetchPrayerDay(now, 0, n) || !fetchPrayerDay(now + 86400, 1, n)) return false;
  struct tm t;
  localtime_r(&now, &t);
  n.ok = true;
  n.forYday = t.tm_yday;
  xSemaphoreTake(lock, portMAX_DELAY);
  pr = n;
  xSemaphoreGive(lock);
  struct tm f;
  localtime_r(&n.at[0][0], &f);
  Serial.printf("Prayer times: Fajr %02d:%02d, Hijri %d/%d/%d\n", f.tm_hour, f.tm_min, n.hDay, n.hMonth, n.hYear);
  return true;
}

bool fetchQuote(const char* symbol, Quote& q) {
  String sym = symbol;
  sym.replace("^", "%5E");  // index symbols, e.g. ^GSPC
  String url = "https://query1.finance.yahoo.com/v8/finance/chart/" + sym + "?range=1d&interval=15m";
  JsonDocument doc;
  if (!getJson(url, doc)) return false;
  JsonObject res = doc["chart"]["result"][0];
  JsonObject meta = res["meta"];
  if (meta.isNull() || !meta["regularMarketPrice"].is<float>()) return false;
  q.ok = true;
  q.at = time(nullptr);
  strncpy(q.symbol, symbol, sizeof(q.symbol) - 1);
  q.price = meta["regularMarketPrice"];
  q.prev = meta["chartPreviousClose"] | (meta["previousClose"] | q.price);
  JsonArray cl = res["indicators"]["quote"][0]["close"];
  float tmp[120];
  int m = 0;
  for (JsonVariant v : cl) {
    if (!v.isNull() && m < 120) tmp[m++] = v.as<float>();
  }
  int from = m > 40 ? m - 40 : 0;  // the last 40, as Pultwerk01
  q.n = m - from;
  for (int i = 0; i < q.n; i++) q.closes[i] = tmp[from + i];
  return true;
}

void fetchQuotes() {
  settings::Ticker t[settings::kMaxTickers];
  int n = settings::tickers(t);
  for (int i = 0; i < n; i++) {
    Quote q;
    if (fetchQuote(t[i].symbol, q)) {
      xSemaphoreTake(lock, portMAX_DELAY);
      int slot = -1;
      for (int k = 0; k < settings::kMaxTickers; k++)
        if (!strcmp(quotes[k].symbol, q.symbol)) slot = k;
      if (slot < 0)  // reuse the oldest slot
        for (int k = 0; k < settings::kMaxTickers; k++)
          if (slot < 0 || quotes[k].at < quotes[slot].at) slot = k;
      quotes[slot] = q;
      xSemaphoreGive(lock);
    }
    vTaskDelay(pdMS_TO_TICKS(300));
  }
}

void task(void*) {
  uint32_t nextWeather = 0, nextAir = 0, nextPrayer = 0, nextQuotes = 0;
  for (;;) {
    bool clockOk = time(nullptr) > 1735689600;  // 2025: the clock is set, so TLS dates check out
    if (WiFi.status() == WL_CONNECTED && clockOk) {
      uint32_t now = millis();
      if ((int32_t)(now - nextWeather) >= 0)
        nextWeather = now + (fetchWeather() ? 10 * 60000UL : 60000UL);
      if ((int32_t)(now - nextAir) >= 0)
        nextAir = now + (fetchAir() ? 30 * 60000UL : 60000UL);
      // prayer times: again when the date has changed, else every 6 h
      time_t tnow = time(nullptr);
      struct tm lt;
      localtime_r(&tnow, &lt);
      bool stale = prayer().forYday != lt.tm_yday;
      if (stale || (int32_t)(now - nextPrayer) >= 0)
        nextPrayer = now + (fetchPrayer() ? 6 * 3600000UL : 60000UL);
      if ((int32_t)(now - nextQuotes) >= 0) {
        fetchQuotes();
        nextQuotes = now + 5 * 60000UL;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
}  // namespace

void begin() {
  lock = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(task, "data", 12288, nullptr, 1, nullptr, 0);
}

Weather weather() {
  xSemaphoreTake(lock, portMAX_DELAY);
  Weather c = w;
  xSemaphoreGive(lock);
  return c;
}

const char* const kPrayerNames[kPrayers] = {"Fajr", "Dhuhr", "Asr", "Maghrib", "Isha"};

Prayer prayer() {
  xSemaphoreTake(lock, portMAX_DELAY);
  Prayer c = pr;
  xSemaphoreGive(lock);
  return c;
}

Quote quote(const char* symbol) {
  Quote c;
  xSemaphoreTake(lock, portMAX_DELAY);
  for (auto& q : quotes)
    if (q.ok && !strcmp(q.symbol, symbol)) c = q;
  xSemaphoreGive(lock);
  return c;
}

int liveSymbols(char out[][17], int max) {
  int n = 0;
  xSemaphoreTake(lock, portMAX_DELAY);
  for (auto& q : quotes)
    if (q.ok && n < max) strcpy(out[n++], q.symbol);
  xSemaphoreGive(lock);
  return n;
}

Air air() {
  xSemaphoreTake(lock, portMAX_DELAY);
  Air c = a;
  xSemaphoreGive(lock);
  return c;
}
}  // namespace data
