#include "data.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "tls_roots.h"
#include "version.h"

namespace data {
namespace {
SemaphoreHandle_t lock;
Weather w;
Air a;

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

void task(void*) {
  uint32_t nextWeather = 0, nextAir = 0;
  for (;;) {
    bool clockOk = time(nullptr) > 1735689600;  // 2025: the clock is set, so TLS dates check out
    if (WiFi.status() == WL_CONNECTED && clockOk) {
      uint32_t now = millis();
      if ((int32_t)(now - nextWeather) >= 0)
        nextWeather = now + (fetchWeather() ? 10 * 60000UL : 60000UL);
      if ((int32_t)(now - nextAir) >= 0)
        nextAir = now + (fetchAir() ? 30 * 60000UL : 60000UL);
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

Air air() {
  xSemaphoreTake(lock, portMAX_DELAY);
  Air c = a;
  xSemaphoreGive(lock);
  return c;
}
}  // namespace data
