#include "web.h"

#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

#include "display.h"
#include "light.h"
#include "updater.h"
#include "version.h"
#include "wifi_setup.h"

namespace web {
namespace {
WebServer server(80);
volatile bool updateRequested = false;
String lastCheck = "not checked yet";
String uploadError;

String uptime() {
  uint32_t s = millis() / 1000;
  char b[32];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu", (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24),
           (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  return b;
}

const char kStyle[] =
    "<meta name=viewport content='width=device-width,initial-scale=1'><style>"
    "body{font:16px system-ui;margin:24px;max-width:480px;color:#222}"
    "td{padding:4px 12px 4px 0;vertical-align:top}td:first-child{color:#777}"
    "button,input{font:inherit;padding:10px 14px;margin:6px 0;border-radius:6px}"
    "button{background:#c2462a;color:#fff;border:0}button.plain{background:#eee;color:#222}"
    "form{margin:0 0 10px}h3{margin-top:28px}</style>";

void handleRoot() {
  const esp_partition_t* run = esp_ota_get_running_partition();
  String p = String("<!doctype html><title>Kapselwerk</title>") + kStyle + "<h2>Kapselwerk</h2><table>";
  p += "<tr><td>Firmware</td><td>" + String(fwVersion()) + " (" + updater::bootState() + ", slot " +
       (run ? run->label : "?") + ")</td></tr>";
  p += "<tr><td>Updates</td><td>" + lastCheck + "</td></tr>";
  if (!updater::rolledBack().isEmpty())
    p += "<tr><td>Rolled back</td><td><b>" + updater::rolledBack() +
         "</b> did not run 60 s, so Kapselwerk went back to " + fwVersion() + "</td></tr>";
  p += "<tr><td>Light</td><td>" +
       (light::present() ? String(light::lux(), 1) + " lux, " + (light::night() ? "night (red, dim)" : "day")
        : light::lost()  ? String("sensor stopped answering: staying in day mode")
                         : String("no sensor")) +
       "</td></tr>";
  p += "<tr><td>Wi-Fi</td><td>" + WiFi.SSID() + ", " + String(WiFi.RSSI()) + " dBm, " +
       WiFi.localIP().toString() + "</td></tr>";
  p += "<tr><td>Up</td><td>" + uptime() + "</td></tr>";
  p += "<tr><td>Memory</td><td>" + String(ESP.getFreeHeap() / 1024) + " KB free, PSRAM " +
       String(ESP.getFreePsram() / 1024) + " KB free</td></tr></table>";
  if (light::present()) {
    p += "<h3>Night mode</h3><form method=post action=/light>"
         "Red and dim below <input name=night type=number step=0.1 min=0 style='width:80px' value=" +
         String(light::nightOn(), 1) +
         "> lux, back to day above <input name=day type=number step=0.1 min=0 style='width:80px' value=" +
         String(light::dayOn(), 1) +
         "> lux. <button class=plain>Save</button></form>"
         "<p>The reading above is live: reload to see it change. Set the first a little above what the room "
         "reads with the lights off, the second a little below what it reads with them on.</p>";
  }
  p += "<h3>Brightness</h3><form method=post action=/brightness>"
       "Day <input name=day type=number min=8 max=255 style='width:80px' value=" +
       String(display::dayLevel()) +
       "> night <input name=night type=number min=1 max=255 style='width:80px' value=" +
       String(display::nightLevel()) +
       "> (out of 255) <button class=plain>Save</button></form>";
  p += "<h3>Update</h3><form method=post action=/update/check><button>Update now</button></form>"
       "<p>Checks github.com/" KAPSEL_REPO " for a newer release and installs it.</p>"
       "<form method=post action=/update/upload enctype=multipart/form-data>"
       "<input type=file name=fw accept='.bin'><button class=plain>Upload firmware.bin</button></form>";
  p += "<h3>Other</h3><form method=post action=/restart><button class=plain>Restart</button></form>"
       "<form method=post action=/wifi/forget onsubmit=\"return confirm('Forget the Wi-Fi network and "
       "open the setup hotspot?')\"><button class=plain>Forget Wi-Fi</button></form>";
  server.send(200, "text/html", p);
}

void reply(const String& msg, int refreshSec) {
  String p = String("<!doctype html>") + kStyle;
  if (refreshSec) p += "<meta http-equiv=refresh content='" + String(refreshSec) + ";url=/'>";
  p += "<p>" + msg + "</p><p><a href=/>Back</a></p>";
  server.send(200, "text/html", p);
}
}  // namespace

void begin() {
  server.on("/", handleRoot);
  server.on("/update/check", HTTP_POST, [] {
    updateRequested = true;
    reply("Checking GitHub for a newer release. If there is one, the screen shows the progress and "
          "Kapselwerk restarts. This page reloads in 60 s.",
          60);
  });
  server.on(
      "/update/upload", HTTP_POST,
      [] {
        if (uploadError.isEmpty()) {
          reply("Installed. Restarting; this page reloads in 20 s.", 20);
          delay(800);
          ESP.restart();
        } else {
          reply("Upload failed: " + uploadError, 0);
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
  server.on("/brightness", HTTP_POST, [] {
    display::setLevels(server.arg("day").toInt(), server.arg("night").toInt());
    reply("Saved: day " + String(display::dayLevel()) + ", night " + String(display::nightLevel()) + ".", 3);
  });
  server.on("/light", HTTP_POST, [] {
    float n = server.arg("night").toFloat(), d = server.arg("day").toFloat();
    if (light::setLevels(n, d))
      reply("Saved: night below " + String(n, 1) + " lux, day above " + String(d, 1) + " lux.", 3);
    else
      reply("Not saved: the night level must be lower than the day level (both 0 to 1000 lux).", 0);
  });
  server.on("/restart", HTTP_POST, [] {
    reply("Restarting; this page reloads in 15 s.", 15);
    delay(500);
    ESP.restart();
  });
  server.on("/wifi/forget", HTTP_POST, [] {
    wifi::forget();
    reply("Forgotten. Kapselwerk restarts and opens the Kapselwerk-Setup hotspot.", 0);
    delay(800);
    ESP.restart();
  });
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
