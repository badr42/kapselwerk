#include "updater.h"

#include <HTTPClient.h>
#include <Preferences.h>
#include <HTTPUpdate.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>

#include "display.h"
#include "github_roots.h"
#include "version.h"

// Arduino-ESP32 marks a new build good at boot unless this returns true; the
// unit does it itself after 60 s of running instead (confirmLoop).
extern "C" bool verifyRollbackLater() { return true; }

namespace updater {
namespace {
bool confirmed = false;
const char* state = "confirmed";
String rollback;
bool rollbackRead = false;

// What is being tried: saved just before restarting into a new build, cleared
// once that build is marked good. Still set at a later start while a
// different build runs = the bootloader rolled it back.
void setTrying(const String& what) {
  Preferences p;
  p.begin("update", false);
  p.putString("trying", what);
  p.end();
}

// "v1.2.3" -> 1002003; anything unparsable -> -1.
long versionNumber(const String& tag) {
  int a = 0, b = 0, c = 0;
  const char* s = tag.c_str();
  if (*s == 'v' || *s == 'V') s++;
  if (sscanf(s, "%d.%d.%d", &a, &b, &c) < 2) return -1;
  return a * 1000000L + b * 1000L + c;
}

String jsonString(const String& body, const char* key) {
  String k = String("\"") + key + "\"";
  int i = body.indexOf(k);
  if (i < 0) return "";
  i = body.indexOf('"', body.indexOf(':', i + k.length()) + 1);
  int j = body.indexOf('"', i + 1);
  return (i < 0 || j < 0) ? "" : body.substring(i + 1, j);
}
}  // namespace

Check check() {
  Check r;
  WiFiClientSecure tls;
  tls.setCACert(kGithubRoots);
  HTTPClient http;
  String url = "https://api.github.com/repos/" KAPSEL_REPO "/releases/latest";
  if (!http.begin(tls, url)) {
    r.message = "could not reach GitHub";
    return r;
  }
  http.setUserAgent(String("Kapselwerk/") + fwVersion());
  http.addHeader("Accept", "application/vnd.github+json");
  http.setTimeout(15000);
  int code = http.GET();
  if (code == 404) {
    r.message = "no release published yet";
  } else if (code != 200) {
    r.message = "GitHub answered " + String(code) + (code < 0 ? " (" + http.errorToString(code) + ")" : "");
  } else {
    r.latest = jsonString(http.getString(), "tag_name");
    long have = versionNumber(fwVersion()), want = versionNumber(r.latest);
    r.ok = want >= 0;
    r.newer = r.ok && (have < 0 || want > have);  // a dev build counts as older than any release
    r.message = !r.ok ? "latest release has no version tag"
                : r.newer ? "newer release " + r.latest + " available"
                          : "up to date (" + r.latest + ")";
  }
  http.end();
  Serial.printf("Update check: %s\n", r.message.c_str());
  return r;
}

String install(const String& tag) {
  String url = "https://github.com/" KAPSEL_REPO "/releases/download/" + tag + "/firmware.bin";
  Serial.printf("Installing %s from %s\n", tag.c_str(), url.c_str());
  display::message("UPDATING", ("to " + tag).c_str(), "keep it plugged in");
  display::progress(0);
  WiFiClientSecure tls;
  tls.setCACert(kGithubRoots);  // github.com redirects to its asset host; both roots are in here
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(false);
  httpUpdate.onProgress([](int done, int total) {
    static int last = -1;
    int pct = total > 0 ? (int)(100LL * done / total) : 0;
    if (pct != last) {
      last = pct;
      display::progress(pct);
    }
  });
  t_httpUpdate_return ret = httpUpdate.update(tls, url);
  if (ret == HTTP_UPDATE_OK) {
    setTrying(tag);
    display::message("UPDATED", tag.c_str(), "restarting");
    Serial.println("Update installed, restarting");
    delay(1500);
    ESP.restart();
  }
  String why = httpUpdate.getLastErrorString();
  Serial.printf("Update failed: %s\n", why.c_str());
  return why;
}

bool uploadBegin(size_t size) {
  display::message("UPDATING", "from the web page", "keep it plugged in");
  display::progress(0);
  return Update.begin(size ? size : UPDATE_SIZE_UNKNOWN);
}

bool uploadWrite(uint8_t* data, size_t len) {
  bool ok = Update.write(data, len) == len;
  if (Update.size()) display::progress(100 * Update.progress() / Update.size());
  return ok;
}

String uploadEnd() {
  if (!Update.end(true)) return Update.errorString();
  setTrying("an upload");
  display::message("UPDATED", "from the web page", "restarting");
  return "";
}

const char* bootState() {
  static bool read = false;
  if (!read) {
    read = true;
    esp_ota_img_states_t s;
    const esp_partition_t* running = esp_ota_get_running_partition();
    if (esp_ota_get_state_partition(running, &s) == ESP_OK) {
      state = s == ESP_OTA_IMG_PENDING_VERIFY ? "pending" : "confirmed";
      confirmed = s != ESP_OTA_IMG_PENDING_VERIFY;
    } else {
      state = "factory";  // flashed over USB: nothing to confirm
      confirmed = true;
    }
  }
  return state;
}

String rolledBack() {
  if (!rollbackRead) {
    rollbackRead = true;
    Preferences p;
    p.begin("update", true);
    String trying = p.getString("trying", "");
    p.end();
    // A pending build is the one being tried; anything else running means it was rolled back.
    if (!trying.isEmpty() && strcmp(bootState(), "pending") != 0 && trying != fwVersion()) {
      rollback = trying;
      setTrying("");
      Serial.printf("Rolled back: %s did not run 60 s, back on %s\n", trying.c_str(), fwVersion());
    }
  }
  return rollback;
}

void confirmLoop() {
  bootState();
  if (confirmed || millis() < 60000) return;
  if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
    Serial.println("This build ran 60 s: marked good, no rollback");
    state = "confirmed";
  }
  setTrying("");
  confirmed = true;
}
}  // namespace updater
