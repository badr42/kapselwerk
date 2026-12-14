#include "web.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

#include "alarm.h"
#include "control.h"
#include "data.h"
#include "display.h"
#include "light.h"
#include "gauge.h"
#include "oled_view.h"
#include "photos.h"
#include <LittleFS.h>
#include "settings.h"
#include "sound.h"
#include "updater.h"
#include "version.h"
#include "web_page.h"  // generated from firmware/web/index.html by tools/embed_web.py
#include "wifi_setup.h"

namespace web {
namespace {
WebServer server(80);
volatile bool updateRequested = false;
String lastCheck = "not checked yet";
String uploadError;
String photoSaved, photoError;

struct Meta {
  screens::Id id;
  const char* name;
  const char* desc;
};
const Meta kCatalogue[] = {
    {screens::Clock, "Clock", "Time and date"},
    {screens::Weather, "Weather", "Now, with today's high and low"},
    {screens::Forecast, "Forecast", "The next three days"},
    {screens::Air, "Air quality", "European AQI, PM2.5 and PM10"},
    {screens::Uv, "UV index", "Now, and today's peak"},
    {screens::Wind, "Wind", "Speed, direction and humidity"},
    {screens::Sun, "Sun", "Sunrise, sunset and daylight left"},
    {screens::Prayer, "Prayer times", "The next prayer, counting down (Umm al-Qura)"},
    {screens::Hijri, "Hijri date", "Today in the Umm al-Qura calendar"},
    {screens::Moon, "Moon", "Phase and how much is lit"},
    {screens::Calendar, "Calendar", "This month at a glance"},
    {screens::Countdown, "Countdown", "Days to a date you set"},
    {screens::Price, "Prices", "Your tickers, one after another"},
    {screens::Photo, "Photos", "Your photos, a different one each time"},
};

int idFromName(const char* n) {
  if (!n) return -1;
  for (int i = 0; i < screens::kCount; i++)
    if (strcmp(n, screens::name((screens::Id)i)) == 0) return i;
  return -1;
}

void sendJson(int code, JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", out);
}

void sendError(int code, const char* msg) {
  JsonDocument d;
  d["error"] = msg;
  sendJson(code, d);
}

void fillSettings(JsonObject o) {
  JsonArray sc = o["screens"].to<JsonArray>();
  for (int i = 0; i < settings::screenCount(); i++) {
    const settings::ScreenCfg& c = settings::screen(i);
    JsonObject e = sc.add<JsonObject>();
    e["id"] = screens::name(c.id);
    e["enabled"] = c.enabled;
    e["seconds"] = c.seconds;
  }
  settings::Countdown cd = settings::countdown();
  o["countdown"]["label"] = cd.label;
  o["countdown"]["date"] = cd.date;
  settings::Ticker t[settings::kMaxTickers];
  int n = settings::tickers(t);
  JsonArray tk = o["tickers"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject e = tk.add<JsonObject>();
    e["symbol"] = t[i].symbol;
    e["label"] = t[i].label;
  }
  JsonArray oi = o["oled"]["items"].to<JsonArray>();
  for (int i = 0; i < oled_view::kItems; i++)
    if (oled_view::items() & (1 << i)) oi.add(oled_view::itemId((oled_view::Item)i));
  o["gauge"]["metric"] = gauge::metricId(gauge::metric());
  settings::Radar rd = settings::radar();
  JsonObject ro = o["radar"].to<JsonObject>();
  ro["home"] = rd.home;
  if (!rd.home || rd.lat != 0 || rd.lon != 0) {
    ro["lat"] = rd.lat;
    ro["lon"] = rd.lon;
  }
  ro["radius_nm"] = rd.radiusNm;
  const wake::Config& a = wake::config();
  JsonObject al = o["alarm"].to<JsonObject>();
  al["enabled"] = a.enabled;
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", a.hour % 24, a.minute % 60);
  al["time"] = hm;
  JsonArray days = al["days"].to<JsonArray>();  // 0 = Sunday
  for (int i = 0; i < 7; i++)
    if (a.days & (1 << i)) days.add(i);
  al["sunrise_min"] = a.sunriseMin;
  al["snooze_min"] = a.snoozeMin;
  al["volume"] = a.volume;
  JsonObject d = o["display"].to<JsonObject>();
  d["day"] = display::dayLevel();
  d["night"] = display::nightLevel();
  d["night_below"] = light::nightOn();
  d["day_above"] = light::dayOn();
}

void fillStatus(JsonObject o) {
  o["slide_id"] = screens::name(control::current());
  o["paused"] = control::paused();
  o["night"] = display::night();
  o["brightness"] = display::brightness();
  o["light"] = light::present() ? "ok" : light::lost() ? "lost" : "none";
  if (light::present()) o["lux"] = roundf(light::lux() * 10) / 10;
  data::Weather w = data::weather();
  if (w.ok) o["outdoor_c"] = roundf(w.temp * 10) / 10;
  char live[settings::kMaxTickers][17];
  int nl = data::liveSymbols(live, settings::kMaxTickers);
  JsonArray q = o["quotes_ok"].to<JsonArray>();
  for (int i = 0; i < nl; i++) q.add(live[i]);
  o["oled_found"] = oled_view::present();
  o["oled_text"] = oled_view::showing();
  o["gauge_hold"] = gauge::holding();
  o["gauge_us0"] = gauge::us0();
  o["gauge_us100"] = gauge::us100();
  String gl, gv;
  if (gauge::reading(gl, gv)) {
    gv.replace("\x7F", "°");
    o["gauge_text"] = gl + " " + gv;
  }
  o["radar"] = control::radarOn();
  o["radar_source"] = data::radarSource();
  o["night_manual"] = light::manual();
  wake::State as = wake::state();
  o["alarm_state"] = as == wake::State::Ringing ? "ringing" : as == wake::State::Snoozed ? "snoozed"
                   : as == wake::State::Sunrise ? "sunrise" : "idle";
  time_t nx = wake::next();
  if (nx) o["alarm_next"] = (long)nx;
  o["now"] = (long)time(nullptr);
  o["version"] = fwVersion();
  o["boot_state"] = updater::bootState();
  o["update"] = lastCheck;
  if (!updater::rolledBack().isEmpty()) o["rolled_back"] = updater::rolledBack();
  const esp_partition_t* run = esp_ota_get_running_partition();
  o["slot"] = run ? run->label : "?";
  o["ip"] = WiFi.localIP().toString();
  o["ssid"] = WiFi.SSID();
  o["rssi"] = WiFi.RSSI();
  o["uptime_s"] = millis() / 1000;
  o["heap_kb"] = ESP.getFreeHeap() / 1024;
  o["psram_kb"] = ESP.getFreePsram() / 1024;
}

void handleState() {
  JsonDocument doc;
  fillSettings(doc["settings"].to<JsonObject>());
  JsonArray cat = doc["catalogue"]["screens"].to<JsonArray>();
  for (const Meta& m : kCatalogue) {
    JsonObject e = cat.add<JsonObject>();
    e["id"] = screens::name(m.id);
    e["name"] = m.name;
    e["desc"] = m.desc;
  }
  JsonArray oc = doc["catalogue"]["oled_items"].to<JsonArray>();
  for (int i = 0; i < oled_view::kItems; i++) {
    JsonObject e = oc.add<JsonObject>();
    e["id"] = oled_view::itemId((oled_view::Item)i);
    e["name"] = oled_view::itemName((oled_view::Item)i);
  }
  JsonArray gc = doc["catalogue"]["gauge_metrics"].to<JsonArray>();
  for (int i = 0; i < gauge::kMetrics; i++) {
    JsonObject e = gc.add<JsonObject>();
    e["id"] = gauge::metricId((gauge::Metric)i);
    e["name"] = gauge::metricName((gauge::Metric)i);
    e["desc"] = gauge::metricDesc((gauge::Metric)i);
  }
  fillStatus(doc["status"].to<JsonObject>());
  sendJson(200, doc);
}

void handleStatus() {
  JsonDocument doc;
  fillStatus(doc.to<JsonObject>());
  sendJson(200, doc);
}

void handleSettings() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain")) || !in.is<JsonObject>()) return sendError(400, "expected an object");
  JsonArray sc = in["screens"];
  if (!sc.isNull()) {
    settings::ScreenCfg list[screens::kCount];
    int n = 0;
    for (JsonObject e : sc) {
      int id = idFromName(e["id"]);
      if (id < 0 || n >= screens::kCount) continue;
      list[n++] = {(screens::Id)id, e["enabled"] | true, (uint16_t)(e["seconds"] | 20)};
    }
    settings::setScreens(list, n);
  }
  JsonObject cd = in["countdown"];
  if (!cd.isNull()) {
    settings::Countdown cur = settings::countdown();
    settings::setCountdown(cd["label"] | cur.label, cd["date"] | cur.date);
  }
  JsonArray tk = in["tickers"];
  if (!tk.isNull()) {
    settings::Ticker list[settings::kMaxTickers];
    int n = 0;
    for (JsonObject e : tk) {
      if (n >= settings::kMaxTickers) break;
      strlcpy(list[n].symbol, e["symbol"] | "", sizeof(list[0].symbol));
      strlcpy(list[n].label, e["label"] | "", sizeof(list[0].label));
      n++;
    }
    settings::setTickers(list, n);
  }
  JsonArray oit = in["oled"]["items"];
  if (!oit.isNull()) {
    uint8_t m = 0;
    for (const char* id : oit) {
      int k = oled_view::itemFromId(id);
      if (k >= 0) m |= 1 << k;
    }
    oled_view::setItems(m);
  }
  const char* gm = in["gauge"]["metric"];
  if (gm) {
    int k = gauge::metricFromId(gm);
    if (k < 0) return sendError(400, "unknown gauge metric");
    gauge::setMetric((gauge::Metric)k);
  }
  JsonObject rr = in["radar"];
  if (!rr.isNull()) {
    settings::Radar r = settings::radar();
    if (rr["home"].is<bool>()) r.home = rr["home"];
    if (rr["lat"].is<float>() && rr["lon"].is<float>()) {
      r.lat = rr["lat"];
      r.lon = rr["lon"];
    }
    if (rr["radius_nm"].is<int>()) r.radiusNm = rr["radius_nm"];
    settings::setRadar(r);
  }
  JsonObject al = in["alarm"];
  if (!al.isNull()) {
    wake::Config c = wake::config();
    if (al["enabled"].is<bool>()) c.enabled = al["enabled"];
    int hh, mm;
    const char* t = al["time"];
    if (t && sscanf(t, "%d:%d", &hh, &mm) == 2) {
      c.hour = constrain(hh, 0, 23);
      c.minute = constrain(mm, 0, 59);
    }
    if (al["days"].is<JsonArray>()) {
      c.days = 0;
      for (int dd : al["days"].as<JsonArray>())
        if (dd >= 0 && dd < 7) c.days |= 1 << dd;
    }
    if (al["sunrise_min"].is<int>()) c.sunriseMin = constrain((int)al["sunrise_min"], 0, 60);
    if (al["snooze_min"].is<int>()) c.snoozeMin = constrain((int)al["snooze_min"], 1, 30);
    if (al["volume"].is<int>()) c.volume = constrain((int)al["volume"], 0, 100);
    wake::setConfig(c);
  }
  JsonObject d = in["display"];
  if (!d.isNull()) {
    if (d["day"].is<int>() || d["night"].is<int>())
      display::setLevels(d["day"] | display::dayLevel(), d["night"] | display::nightLevel());
    if (d["night_below"].is<float>() || d["day_above"].is<float>()) {
      if (!light::setLevels(d["night_below"] | light::nightOn(), d["day_above"] | light::dayOn()))
        return sendError(400, "The night level must be lower than the day level");
    }
  }
  JsonDocument out;
  fillSettings(out.to<JsonObject>());
  sendJson(200, out);
}

void handleAction() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) return sendError(400, "expected an object");
  const char* name = in["name"] | "";
  bool ok = true;
  if (!strcmp(name, "next")) control::next();
  else if (!strcmp(name, "prev")) control::prev();
  else if (!strcmp(name, "pause")) control::togglePause();
  else if (!strcmp(name, "show")) {
    int id = idFromName(in["arg"]);
    if (id < 0) ok = false;
    else control::show((screens::Id)id);
  } else if (!strcmp(name, "show_photo")) {
    String n = in["arg"] | "";
    if (!photos::exists(n)) ok = false;
    else {
      photos::pin(n);
      control::show(screens::Photo);
    }
  } else if (!strcmp(name, "radar")) {
    control::toggleRadar();
  } else if (!strcmp(name, "toggle_night")) {
    light::toggleManual();
  } else if (!strcmp(name, "sound_test")) {
    sound::play(sound::Retro, in["arg"] | (int)wake::config().volume);
  } else if (!strcmp(name, "alarm_stop")) {
    wake::stop();
  } else if (!strcmp(name, "alarm_snooze")) {
    wake::snooze();
  } else if (!strcmp(name, "gauge_hold")) {  // arg 0, 50, 100, or -1 to let go
    int at = in["arg"] | -2;
    if (at == -1) gauge::hold(-1);
    else if (at == 0 || at == 50 || at == 100) gauge::hold(at);
    else ok = false;
  } else if (!strcmp(name, "gauge_nudge")) {  // arg {end: 0|100, dir: -1|1, us: 1..100}
    int us = in["arg"]["us"] | 0;
    ok = us >= 1 && us <= 100 && gauge::nudge(in["arg"]["end"] | -1, in["arg"]["dir"] | 0, us);
  } else if (!strcmp(name, "gauge_reset")) {
    gauge::resetCalibration();
  } else if (!strcmp(name, "update")) updateRequested = true;
  else if (!strcmp(name, "restart") || !strcmp(name, "wifi_forget")) {
    if (!strcmp(name, "wifi_forget")) wifi::forget();
    JsonDocument d;
    d["ok"] = true;
    sendJson(200, d);
    delay(600);
    ESP.restart();
  } else ok = false;
  JsonDocument d;
  d["ok"] = ok;
  sendJson(ok ? 200 : 400, d);
}

// The live frame, halved to 180 x 180 (2 x 2 average), as a top-down 16-bit
// BMP with RGB565 bit fields: browsers show it as is, no encoder needed.
void handleScreen() {
  const int W = 180, H = 180;
  uint16_t* px = display::canvas().pixels();
  if (!px) return sendError(503, "no frame");
  uint8_t head[66] = {'B', 'M'};
  auto put32 = [&](int at, uint32_t v) {
    for (int i = 0; i < 4; i++) head[at + i] = v >> (8 * i);
  };
  put32(2, sizeof(head) + W * H * 2);
  put32(10, sizeof(head));
  put32(14, 40);
  put32(18, W);
  put32(22, (uint32_t)-H);  // negative: rows top to bottom
  head[26] = 1;             // planes
  head[28] = 16;            // bits per pixel
  put32(30, 3);             // BI_BITFIELDS
  put32(34, W * H * 2);
  put32(54, 0xF800);
  put32(58, 0x07E0);
  put32(62, 0x001F);
  server.setContentLength(sizeof(head) + W * H * 2);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "image/bmp", "");
  server.sendContent((const char*)head, sizeof(head));
  static uint16_t row[W];
  for (int y = 0; y < H; y++) {
    const uint16_t* a = px + (2 * y) * Canvas::W;
    const uint16_t* b = a + Canvas::W;
    for (int x = 0; x < W; x++) {
      uint16_t p[4] = {a[2 * x], a[2 * x + 1], b[2 * x], b[2 * x + 1]};
      int r = 0, g = 0, bl = 0;
      for (uint16_t q : p) {
        r += q >> 11;
        g += (q >> 5) & 63;
        bl += q & 31;
      }
      row[x] = ((r / 4) << 11) | ((g / 4) << 5) | (bl / 4);
    }
    server.sendContent((const char*)row, sizeof(row));
  }
}
}  // namespace

void begin() {
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", (const char*)kWebPageGz, sizeof(kWebPageGz));
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/screen.bmp", HTTP_GET, handleScreen);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/action", HTTP_POST, handleAction);
  server.on(
      "/api/update/upload", HTTP_POST,
      [] {
        JsonDocument d;
        d["ok"] = uploadError.isEmpty();
        if (!uploadError.isEmpty()) d["error"] = uploadError;
        sendJson(uploadError.isEmpty() ? 200 : 400, d);
        if (uploadError.isEmpty()) {
          delay(800);
          ESP.restart();
        }
      },
      [] {
        HTTPUpload& u = server.upload();
        if (u.status == UPLOAD_FILE_START) {
          uploadError = "";
          if (!updater::uploadBegin(0)) uploadError = "could not start";
        } else if (u.status == UPLOAD_FILE_WRITE && uploadError.isEmpty()) {
          if (!updater::uploadWrite(u.buf, u.currentSize)) uploadError = "write failed";
        } else if (u.status == UPLOAD_FILE_END && uploadError.isEmpty()) {
          uploadError = updater::uploadEnd();
        } else if (u.status == UPLOAD_FILE_ABORTED) {
          uploadError = "upload aborted";
        }
      });
  server.on("/api/photos", HTTP_GET, [] {
    static photos::Info items[120];
    int n = photos::list(items, 120);
    JsonDocument d;
    JsonArray a = d["photos"].to<JsonArray>();
    for (int i = 0; i < n; i++) {
      JsonObject o = a.add<JsonObject>();
      o["name"] = items[i].name;
      o["size"] = items[i].size;
      o["mtime"] = (long)items[i].mtime;
    }
    d["free_kb"] = photos::freeBytes() / 1024;
    d["total_kb"] = photos::totalBytes() / 1024;
    sendJson(200, d);
  });
  server.on("/api/photos/thumb", HTTP_GET, [] {
    String n = server.arg("name");
    if (!photos::exists(n) || n.indexOf('/') >= 0) return sendError(404, "no such photo");
    File f = LittleFS.open(photos::path(n), "r");
    server.sendHeader("Cache-Control", "max-age=86400");
    server.streamFile(f, "image/jpeg");
    f.close();
  });
  server.on(
      "/api/photos", HTTP_POST,
      [] {
        if (photoSaved.isEmpty()) return sendError(photoError.length() ? 400 : 500, photoError.length() ? photoError.c_str() : "not saved");
        JsonDocument d;
        d["name"] = photoSaved;
        sendJson(200, d);
      },
      [] {
        HTTPUpload& u = server.upload();
        if (u.status == UPLOAD_FILE_START) {
          photoSaved = "";
          photoError = "";
          if (!photos::uploadBegin(u.filename)) photoError = "photo storage unavailable";
        } else if (u.status == UPLOAD_FILE_WRITE && photoError.isEmpty()) {
          if (!photos::uploadWrite(u.buf, u.currentSize))
            photoError = photos::freeBytes() < 128 * 1024 ? "photo storage is full: delete some first" : "too large";
        } else if (u.status == UPLOAD_FILE_END) {
          photoSaved = photos::uploadEnd(photoError.isEmpty());
          if (photoSaved.isEmpty() && photoError.isEmpty()) photoError = "not a JPEG";
        } else if (u.status == UPLOAD_FILE_ABORTED) {
          photos::uploadEnd(false);
          photoError = "upload aborted";
        }
      });
  server.on("/api/photos", HTTP_DELETE, [] {
    if (!photos::remove(server.arg("name"))) return sendError(404, "no such photo");
    JsonDocument d;
    d["ok"] = true;
    sendJson(200, d);
  });
  server.onNotFound([] { sendError(404, "not found"); });
  server.begin();
  if (MDNS.begin("kapselwerk")) MDNS.addService("http", "tcp", 80);
}

void loop() { server.handleClient(); }

bool takeUpdateRequest() {
  bool r = updateRequested;
  updateRequested = false;
  return r;
}

void setLastCheck(const String& s) { lastCheck = s; }
}  // namespace web
