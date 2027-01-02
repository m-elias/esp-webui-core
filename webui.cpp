// esp-webui-core (plain version) — start-up, helpers and hooks. The page is in plain.cpp.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "webui.h"
#include "plain.h"
#include "platform.h"
#include "webui_config.h"
#include "net.h"
#include "ota.h"
#include "restarts.h"
#include "auth.h"
#include <memory>

namespace webui {

// ---- hooks: the project's versions replace these --------------------------------

__attribute__((weak)) void appBeforeRestart() {}
__attribute__((weak)) void appNote(const String &) {}
__attribute__((weak)) String appHostnameFixed() { return String(); }
__attribute__((weak)) String appHotspotPassword() { return WEBUI_HOTSPOT_PASS; }

uint32_t memFree()   { return ESP.getFreeHeap(); }
uint32_t memLowest() {   // no heap-wide counter on the ESP8266: the lowest value seen at any check
  static uint32_t low = 0xFFFFFFFFu;
  const uint32_t f = ESP.getFreeHeap();
  if (f < low) low = f;
  return low;
}
uint32_t memBlock()  { return ESP.getMaxFreeBlockSize(); }

// ---- helpers ----------------------------------------------------------------------

String formArg(AsyncWebServerRequest *req, const char *name) {
  return req->hasParam(name, true) ? req->getParam(name, true)->value() : String();
}
int intArg(AsyncWebServerRequest *r, const char *name, int def) {
  String v = formArg(r, name);
  return v.length() ? v.toInt() : def;
}
void redirect(AsyncWebServerRequest *r, const String &to) {
  AsyncWebServerResponse *res = r->beginResponse(302, "text/plain", "");
  res->addHeader("Location", to);
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
}

void sendPieces(AsyncWebServerRequest *r, const char *type, std::function<bool(int, String &)> piece,
                const String &downloadAs) {
  struct St { std::function<bool(int, String &)> fn; int i = 0; String cur; size_t off = 0; bool done = false; };
  auto st = std::make_shared<St>();
  st->fn = std::move(piece);
  AsyncWebServerResponse *res = r->beginChunkedResponse(type, [st](uint8_t *buf, size_t max, size_t) -> size_t {
    size_t n = 0;
    while (n < max) {
      if (st->off >= st->cur.length()) {
        if (st->done) break;
        st->cur = ""; st->off = 0;
        if (!st->fn(st->i++, st->cur)) { st->done = true; st->cur = ""; break; }
        continue;
      }
      const size_t k = std::min(max - n, (size_t)st->cur.length() - st->off);
      memcpy(buf + n, st->cur.c_str() + st->off, k);
      n += k; st->off += k;
    }
    memLowest();                                 // the page's own low counts too
    return n;
  });
  if (downloadAs.length()) res->addHeader("Content-Disposition", "attachment; filename=\"" + downloadAs + "\"");
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
}

void factoryReset() {
  static const char *const NAMESPACES[] = { "net", "auth", WEBUI_APP_NAMESPACES };
  for (const char *ns : NAMESPACES) {
    Preferences p;
    if (p.begin(ns, false)) { p.clear(); p.end(); }
  }
  Serial.printf("[%7.1fs] webui: FACTORY RESET: all settings erased, restarting\r\n", millis() / 1000.0);
  restarts::because("Factory reset");
  Serial.flush();
  delay(200);
  appBeforeRestart();
  ESP.restart();
}

// ---- start-up -----------------------------------------------------------------------------

void begin() {
  restarts::begin();
  ota::begin();
  auth::begin();
  net::begin();
}

void loop() {
  restarts::loop();
  net::loop();
  ota::loop(true);
  auth::loop();
  plain::loop();
}

}  // namespace webui
