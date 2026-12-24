// esp-webui-core — browser-tab and home-screen icons, and the icon upload.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Icons come from, in order:
//   1. a picture uploaded on the device (Settings card WEBUI_CARD_ICON; LittleFS),
//      for home screens (and tabs when the project has no tab icon);
//   2. the project's own PNGs (the appIcons() hook);
//   3. none: /favicon.ico and the others answer "no content", so browsers show
//      their own blank icon and phones make one from the page.
#include "webui.h"
#include "webui_config.h"
#include "auth.h"
#include "platform.h"
#include <LittleFS.h>

namespace webui {

__attribute__((weak)) const AppIcons *appIcons() { return nullptr; }

static bool s_fs = false;
static uint32_t s_ver = 1;
static Preferences s_prefs;          // "ui": iconv
static String s_err;
static File s_file;
static AsyncWebServerRequest *s_req = nullptr;   // the upload in progress

uint32_t iconVersion() { return s_ver; }
static void bumpVersion() { s_ver++; s_prefs.putUInt("iconv", s_ver); }

// An uploaded icon is two files: icon-512.jpg (JPEG keeps it small: Android wants a
// large icon) and icon-180.png (iPhones, the 192 link, and tabs if needed).
static bool uploaded() { return s_fs && LittleFS.exists("/icon-512.jpg") && LittleFS.exists("/icon-180.png"); }

#if WEBUI_ESP8266
static size_t fsTotal() { FSInfo i; return s_fs && LittleFS.info(i) ? i.totalBytes : 0; }
static size_t fsUsed()  { FSInfo i; return s_fs && LittleFS.info(i) ? i.usedBytes : 0; }
#else
static size_t fsTotal() { return s_fs ? LittleFS.totalBytes() : 0; }
static size_t fsUsed()  { return s_fs ? LittleFS.usedBytes() : 0; }
#endif

static bool has(const Image &i) { return i.data && i.len; }

static void sendImage(AsyncWebServerRequest *r, const Image &img, const char *cache) {
  const uint8_t *data = img.data; const size_t len = img.len;
  webui::sendInTurn(r, [data, len, cache](AsyncWebServerRequest *q) {
#if WEBUI_ESP8266
    AsyncWebServerResponse *res = q->beginResponse_P(200, "image/png", data, len);
#else
    AsyncWebServerResponse *res = q->beginResponse(200, "image/png", data, len);
#endif
    res->addHeader("Cache-Control", cache);
    q->send(res);
  });
}
static void sendFile(AsyncWebServerRequest *r, const char *path) {
  webui::sendInTurn(r, [path](AsyncWebServerRequest *q) {
    AsyncWebServerResponse *res = q->beginResponse(LittleFS, path, String(path).endsWith(".jpg") ? "image/jpeg" : "image/png");
    res->addHeader("Cache-Control", "no-cache");
    q->send(res);
  });
}
static void none(AsyncWebServerRequest *r) {
  AsyncWebServerResponse *res = r->beginResponse(204);
  res->addHeader("Cache-Control", "max-age=3600");
  r->send(res);
}

// Home-screen sizes: the upload, else the project's PNG.
static void sendHome(AsyncWebServerRequest *r, int size) {
  if (uploaded()) { sendFile(r, size == 512 ? "/icon-512.jpg" : "/icon-180.png"); return; }
  const AppIcons *a = appIcons();
  const Image *img = !a ? nullptr : size == 180 ? &a->home180 : size == 192 ? &a->home192 : &a->home512;
  if (img && has(*img)) sendImage(r, *img, "no-cache");
  else if (a && size == 192 && has(a->home180)) sendImage(r, a->home180, "no-cache");
  else none(r);
}

// Tab sizes: the project's tab PNG, else the upload's small PNG.
static void sendTab(AsyncWebServerRequest *r, int size) {
  const AppIcons *a = appIcons();
  const Image *img = !a ? nullptr : size == 48 ? &a->tab48 : &a->tab32;
  if (img && has(*img)) sendImage(r, *img, "max-age=86400");
  else if (a && has(a->tab32)) sendImage(r, a->tab32, "max-age=86400");
  else if (uploaded()) sendFile(r, "/icon-180.png");
  else none(r);
}

static String manifestJson() {
  const AppIcons *a = appIcons();
  const String v = String(s_ver);
  String icons;
  auto add = [&](const char *src, const char *size, const char *type, const char *purpose) {
    if (icons.length()) icons += ',';
    icons += String("{\"src\":\"") + src + "?v=" + v + "\",\"sizes\":\"" + size + "\",\"type\":\"" + type + "\"" +
             (purpose ? String(",\"purpose\":\"") + purpose + "\"" : String()) + "}";
  };
  if (uploaded()) {
    add("/icon-180.png", "180x180", "image/png", nullptr);
    add("/icon-512.jpg", "512x512", "image/jpeg", "any");
    add("/icon-512.jpg", "512x512", "image/jpeg", "maskable");
  } else if (a) {
    if (has(a->home192) || has(a->home180)) add("/icon-192.png", has(a->home192) ? "192x192" : "180x180", "image/png", nullptr);
    if (has(a->home512)) { add("/icon-512.png", "512x512", "image/png", "any"); add("/icon-512.png", "512x512", "image/png", "maskable"); }
  }
  return String("{\"name\":\"" APP_NAME "\",\"short_name\":\"" WEBUI_SHORT_NAME "\",\"start_url\":\"/\",\"display\":\"standalone\","
                "\"background_color\":\"#111827\",\"theme_color\":\"#111827\",\"icons\":[") + icons + "]}";
}

void addIconRoutes() {
#if WEBUI_ESP8266
  s_fs = LittleFS.begin();                       // formats by itself if the file system is new
#else
  s_fs = LittleFS.begin(true);
#endif
  if (!s_fs) Serial.printf("[%7.1fs] webui: no LittleFS partition: icon upload off\r\n", millis() / 1000.0);
  s_prefs.begin("ui", false);
  s_ver = s_prefs.getUInt("iconv", 1);
  AsyncWebServer &sv = server();

  sv.on("/favicon.ico", HTTP_GET, [](AsyncWebServerRequest *r) { sendTab(r, 32); });
  sv.on("/tab-32.png", HTTP_GET, [](AsyncWebServerRequest *r) { sendTab(r, 32); });
  sv.on("/tab-48.png", HTTP_GET, [](AsyncWebServerRequest *r) { sendTab(r, 48); });
#if WEBUI_HOMESCREEN
  sv.on("/icon-180.png", HTTP_GET, [](AsyncWebServerRequest *r) { sendHome(r, 180); });
  sv.on("/icon-192.png", HTTP_GET, [](AsyncWebServerRequest *r) { sendHome(r, 192); });
  sv.on("/icon-512.png", HTTP_GET, [](AsyncWebServerRequest *r) { sendHome(r, 512); });
  sv.on("/icon-512.jpg", HTTP_GET, [](AsyncWebServerRequest *r) { sendHome(r, 512); });
  sv.on("/manifest.json", HTTP_GET, [](AsyncWebServerRequest *r) {
    AsyncWebServerResponse *res = r->beginResponse(200, "application/manifest+json", manifestJson());
    res->addHeader("Cache-Control", "no-cache");
    r->send(res);
  });
#endif

  sv.on("/api/settings/icon", HTTP_GET, [](AsyncWebServerRequest *r) {
    const AppIcons *a = appIcons();
    const bool builtIn = a && (has(a->home180) || has(a->home192) || has(a->home512));
    sendJson(r, String("{\"custom\":") + (uploaded() ? "true" : "false") + ",\"builtIn\":" + (builtIn ? "true" : "false") +
                ",\"fs\":" + (s_fs ? "true" : "false") + ",\"total\":" + String(fsTotal()) +
                ",\"used\":" + String(fsUsed()) + "}");
  });
  sv.on("/api/settings/icon/default", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (s_fs) for (const char *f : {"/icon-180.png", "/icon-512.jpg"}) LittleFS.remove(f);
    bumpVersion();
    r->send(200, "text/plain", "ok");
  });
  // Upload: icon-512.jpg and icon-180.png in one form. The old icon is removed first,
  // so a failed upload leaves the built-in one.
  sv.on("/api/settings/icon", HTTP_POST,
    [](AsyncWebServerRequest *r) {
      s_req = nullptr;
      if (s_file) s_file.close();
      if (s_err.length()) {
        if (s_fs) { LittleFS.remove("/icon-512.jpg"); LittleFS.remove("/icon-180.png"); }
        r->send(400, "text/plain", s_err);
      } else if (!uploaded()) r->send(400, "text/plain", "Both icon sizes are needed.");
      else { bumpVersion(); r->send(200, "text/plain", "ok"); }
    },
    [](AsyncWebServerRequest *r, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (r != s_req) {                          // first file of a new upload
        s_req = r;
        s_err = "";
        if (auth::roleOf(r) != auth::Role::Admin) s_err = "Admin sign-in needed.";
        else if (!s_fs) s_err = "This device has no room for files.";
        else for (const char *f : {"/icon-180.png", "/icon-512.jpg"}) LittleFS.remove(f);
      }
      if (s_err.length()) return;                // the rest of a failed upload is ignored
      if (index == 0) {
        if (s_file) s_file.close();
        if (filename != "icon-512.jpg" && filename != "icon-180.png") s_err = "Unexpected file " + filename;
        else if (!(s_file = LittleFS.open("/" + filename, "w"))) s_err = "Couldn't save " + filename;
        if (s_err.length()) return;
      }
      if (index + len > 72 * 1024) { s_err = "That picture makes too big a file. Try a simpler picture."; s_file.close(); LittleFS.remove("/" + filename); return; }
      if (len && s_file.write(data, len) != len) { s_err = "Ran out of room saving " + filename; s_file.close(); LittleFS.remove("/" + filename); return; }
      if (final) s_file.close();
    });
}

}  // namespace webui
