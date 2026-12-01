#include "wifi_setup.h"

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "display.h"

namespace wifi {
namespace {
Preferences prefs;
DNSServer dns;
WebServer* portal = nullptr;
bool active = false, hasSaved = false;
char apPass[16];
uint32_t lastRetry = 0;

// Pultwerk01's timings ([wifi] in config.example.toml)
constexpr uint32_t kRetrySavedMs = 300000;  // retry the saved network every 5 min

String readPref(const char* key) {
  prefs.begin("wifi", true);
  String v = prefs.getString(key, "");
  prefs.end();
  return v;
}

String htmlEscape(const String& s) {
  String o;
  for (char c : s) {
    if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '&') o += "&amp;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

void handleRoot() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) WiFi.scanNetworks(true);
  String opts;
  for (int i = 0; i < n; i++) {
    String s = htmlEscape(WiFi.SSID(i));
    if (s.length()) opts += "<option value=\"" + s + "\">" + s + "</option>";
  }
  if (n >= 0) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true);  // fresh list for the next visit
  }
  String page =
      "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
      "<title>Kapselwerk setup</title><style>body{font:16px system-ui;margin:24px;max-width:420px}"
      "input,select,button{font:inherit;width:100%;padding:10px;margin:6px 0 14px;box-sizing:border-box}"
      "button{background:#c2462a;color:#fff;border:0;border-radius:6px}</style>"
      "<h2>Kapselwerk Wi-Fi</h2><form method=post action=/save>"
      "<label>Network</label><select name=pick onchange=\"ssid.value=this.value\">"
      "<option value=''>choose, or type below</option>" +
      opts +
      "</select><input id=ssid name=ssid placeholder='Network name' required>"
      "<label>Password</label><input name=pass type=password placeholder='Leave empty if open'>"
      "<button>Join</button></form><p>2.4 GHz networks only. Reload for a fresh list.</p>";
  portal->send(200, "text/html", page);
}

void handleSave() {
  String ssid = portal->arg("ssid"), pass = portal->arg("pass");
  if (ssid.isEmpty()) {
    portal->send(400, "text/plain", "Network name missing");
    return;
  }
  prefs.begin("wifi", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
  portal->send(200, "text/html",
               "<meta name=viewport content='width=device-width'><p>Saved. Kapselwerk restarts and joins "
               "<b>" + htmlEscape(ssid) + "</b>. Then open <b>http://kapselwerk.local</b>.</p>");
  delay(800);
  ESP.restart();
}
}  // namespace

String savedSsid() { return readPref("ssid"); }

bool connectSaved() {
  String ssid = readPref("ssid"), pass = readPref("pass");
  if (ssid.isEmpty()) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("kapselwerk");
  WiFi.begin(ssid.c_str(), pass.c_str());
  display::message("KAPSELWERK", "Joining Wi-Fi", ssid.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(100);
  return WiFi.status() == WL_CONNECTED;
}

void startPortal() {
  uint64_t mac = ESP.getEfuseMac();
  snprintf(apPass, sizeof(apPass), "kapsel%04X", (unsigned)((mac >> 32) & 0xFFFF));
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Kapselwerk-Setup", apPass);
  delay(100);
  IPAddress ip = WiFi.softAPIP();
  dns.start(53, "*", ip);
  portal = new WebServer(80);
  portal->on("/", handleRoot);
  portal->on("/save", HTTP_POST, handleSave);
  portal->onNotFound([] {  // captive portal: every page leads to setup
    portal->sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    portal->send(302, "text/plain", "");
  });
  portal->begin();
  WiFi.scanNetworks(true);
  active = true;
  hasSaved = !savedSsid().isEmpty();
  lastRetry = millis();
  char pw[32];
  snprintf(pw, sizeof(pw), "password %s", apPass);
  display::message("WI-FI SETUP", "Join Kapselwerk-Setup", pw, ip.toString().c_str());
  Serial.printf("Setup hotspot Kapselwerk-Setup, password %s, page http://%s/\n", apPass,
                ip.toString().c_str());
}

bool portalActive() { return active; }

void portalLoop() {
  if (!active) return;
  dns.processNextRequest();
  portal->handleClient();
  // The saved network may just have been down: try it again now and then,
  // but only while nobody is using the setup page.
  if (hasSaved && WiFi.softAPgetStationNum() == 0 && millis() - lastRetry > kRetrySavedMs) {
    lastRetry = millis();
    WiFi.begin(readPref("ssid").c_str(), readPref("pass").c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
    if (WiFi.status() == WL_CONNECTED) ESP.restart();  // start again in normal mode
  }
}

void forget() {
  prefs.begin("wifi", false);
  prefs.clear();
  prefs.end();
}
}  // namespace wifi
