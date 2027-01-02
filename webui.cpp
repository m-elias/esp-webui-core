// esp-webui-core — the web server, sign-in checks and the shared routes.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "webui.h"
#include "platform.h"
#if !WEBUI_ESP8266
#include <esp_heap_caps.h>
#include <esp_flash.h>
#endif
#include "webui_config.h"
#include "net.h"
#include "eth.h"
#include "ota.h"
#include "restarts.h"
#include "devlog.h"
#include "auth.h"
#include "accounts.h"
#include "styles.h"
#include "pages.h"
#include "assets_gz.h"
#if WEBUI_ESP8266
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif
#include <memory>

namespace webui {

static AsyncWebServer s_server(80);
static bool s_started = false;
static String s_uploadError;
static bool s_updating = false;     // appUpdating(true) was called for this upload
static bool s_uploadDone = false;
static volatile uint32_t s_factoryResetAt = 0;
static Preferences s_ui;     // "ui": accent colour
static String s_accent;      // "" = default

AsyncWebServer &server() { return s_server; }
bool started() { return s_started; }
String accent() { return s_accent; }
void addIconRoutes();   // icons.cpp

// ---- hooks: the project's versions replace these --------------------------------

__attribute__((weak)) Need appNeed(const String &) { return Need::Admin; }
__attribute__((weak)) void appStatus(String &) {}
__attribute__((weak)) void appMe(String &, const auth::Who &) {}
__attribute__((weak)) void appBackup(String &, bool) {}
__attribute__((weak)) bool appBackupPiece(int i, String &out, bool secrets) {
  if (i) return false;
  appBackup(out, secrets);
  return true;
}
__attribute__((weak)) void appBeforeRestart() {}
__attribute__((weak)) void appSignedOut(int) {}
__attribute__((weak)) void appUpdating(bool) {}
__attribute__((weak)) void appNote(const String &) {}
__attribute__((weak)) String appHostnameFixed() { return String(); }
__attribute__((weak)) String appHotspotPassword() { return WEBUI_HOTSPOT_PASS; }

#if WEBUI_ESP8266
uint32_t memFree()   { return ESP.getFreeHeap(); }
uint32_t memLowest() {   // no heap-wide counter on the ESP8266: the lowest value seen at any check
  static uint32_t low = 0xFFFFFFFFu;
  const uint32_t f = ESP.getFreeHeap();
  if (f < low) low = f;
  return low;
}
uint32_t memBlock()  { return ESP.getMaxFreeBlockSize(); }
#else
uint32_t memFree()   { return heap_caps_get_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL); }
uint32_t memLowest() { return heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL); }
uint32_t memBlock()  { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL); }
#endif

// ---- helpers ----------------------------------------------------------------------

static const char *cacheFor(AsyncWebServerRequest *r);

// The next "ICONVER0" at or after `from` in text held in flash (null if none). On the ESP8266
// flash can't be read a byte at a time like RAM, and strstr_P wants the text in RAM and the
// word in flash (the other way round), so it reads with pgm_read_byte.
static const char *findIconVer(const char *from) {
#if WEBUI_ESP8266
  for (const char *p = from;; p++) {
    const uint8_t c = pgm_read_byte(p);
    if (!c) return nullptr;
    if (c == 'I' && !strncmp_P("ICONVER0", p, 8)) return p;
  }
#else
  return strstr(from, "ICONVER0");
#endif
}

static void sendProgmemNow(AsyncWebServerRequest *req, const char *type, const char *data, bool cache) {
  if (!strcmp(type, "text/html") && findIconVer(data)) {
    // Home-screen icon links carry the icon version in place of ICONVER0, so a browser
    // that kept an old icon fetches the new one. Same length in and out, so the page
    // still streams straight from flash.
    struct Patch { const char *data; size_t len; size_t at[4]; int n; char ver[9]; };
    auto p = std::make_shared<Patch>();
    p->data = data; p->len = strlen_P(data); p->n = 0;
    snprintf(p->ver, sizeof(p->ver), "%08lu", (unsigned long)(iconVersion() % 100000000UL));
    for (const char *f = findIconVer(data); f && p->n < 4; f = findIconVer(f + 8)) p->at[p->n++] = f - data;
    AsyncWebServerResponse *r = req->beginResponse(type, p->len, [p](uint8_t *buf, size_t maxLen, size_t index) -> size_t {
      const size_t n = std::min(maxLen, p->len - index);
      WEBUI_MEMCPY_P(buf, p->data + index, n);
      for (int t = 0; t < p->n; t++)
        for (int k = 0; k < 8; k++) {
          const size_t pos = p->at[t] + k;
          if (pos >= index && pos < index + n) buf[pos - index] = p->ver[k];
        }
      return n;
    });
    r->addHeader("Cache-Control", cache ? cacheFor(req) : "no-store");
    req->send(r);
    return;
  }
#if WEBUI_ESP8266
  AsyncWebServerResponse *r = req->beginResponse_P(200, type, (const uint8_t *)data, strlen_P(data));
#else
  AsyncWebServerResponse *r = req->beginResponse(200, type, (const uint8_t *)data, strlen_P(data));
#endif
  r->addHeader("Cache-Control", cache ? cacheFor(req) : "no-store");
  req->send(r);
}



// Pages ask for the shared files with the firmware version in the address
// ("/touch.css?v=1.2.3"), so such an answer never changes: browsers may keep it for
// good, and fetch it again only after a firmware update (new address).
static const char *cacheFor(AsyncWebServerRequest *r) {
  return r->hasParam("v") ? "public, max-age=31536000, immutable" : "max-age=86400";
}

// Gzipped copies (GzAsset, tools/gzip_assets.py). Each is checked against the text it
// was made from the first time it's sent (length and hash); if they differ (a copy not
// regenerated after an edit) or the browser can't take gzip, the plain text goes out.
static uint32_t fnv1a(const char *s, size_t n) {
  uint32_t h = 0x811C9DC5;
  for (size_t i = 0; i < n; i++) h = (h ^ (uint8_t)pgm_read_byte(s + i)) * 0x01000193;
  return h;
}
static bool gzMatches(const char *plain, const GzAsset &gz) {
  static const GzAsset *seen[24]; static bool good[24]; static int n = 0;
  for (int i = 0; i < n; i++) if (seen[i] == &gz) return good[i];
  const size_t len = strlen_P(plain);
  const bool ok = len == gz.srcLen && fnv1a(plain, len) == gz.srcHash;
  if (!ok) devlog::add("web", "a gzipped file doesn't match its source: sending it plain (run tools/gzip_assets.py)");
  if (n < 24) { seen[n] = &gz; good[n] = ok; n++; }
  return ok;
}
static uint32_t crc32Step(uint32_t c, uint8_t b) {
  c ^= b;
  for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  return c;
}
static void sendGzipNow(AsyncWebServerRequest *req, const char *type, const char *plain, const GzAsset &gz, bool cache) {
  const bool html = !strcmp(type, "text/html");
  const AsyncWebHeader *ae = req->getHeader("Accept-Encoding");
  if (!ae || ae->value().indexOf("gzip") < 0 || !gzMatches(plain, gz)) { sendProgmemNow(req, type, plain, cache && !html); return; }
  AsyncWebServerResponse *res;
#if WEBUI_ESP8266
  if (!gz.icons) res = req->beginResponse_P(200, type, gz.gz, gz.gzLen);
#else
  if (!gz.icons) res = req->beginResponse(200, type, gz.gz, gz.gzLen);
#endif
  else {
    // The icon version goes into the stored blocks, and the CRC at the end is redone
    // for the text with it in (the plain text from flash, about 1 ms per 10 KB).
    struct Patch { const GzAsset *gz; char ver[9]; uint8_t crc[4]; };
    auto p = std::make_shared<Patch>();
    p->gz = &gz;
    snprintf(p->ver, sizeof(p->ver), "%08lu", (unsigned long)(iconVersion() % 100000000UL));
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < gz.srcLen;) {
      if (pgm_read_byte(plain + i) == 'I' && i + 8 <= gz.srcLen && !strncmp_P("ICONVER0", plain + i, 8)) {
        for (int k = 0; k < 8; k++) c = crc32Step(c, (uint8_t)p->ver[k]);
        i += 8;
      } else c = crc32Step(c, (uint8_t)pgm_read_byte(plain + i++));
    }
    c = ~c;
    for (int k = 0; k < 4; k++) p->crc[k] = (uint8_t)(c >> (8 * k));
    res = req->beginResponse(type, gz.gzLen, [p](uint8_t *buf, size_t maxLen, size_t index) -> size_t {
      const GzAsset &g = *p->gz;
      const size_t n = std::min(maxLen, (size_t)g.gzLen - index);
      memcpy_P(buf, g.gz + index, n);
      for (int t = 0; t < g.icons; t++)
        for (int k = 0; k < 8; k++) {
          const size_t pos = g.iconAt[t] + k;
          if (pos >= index && pos < index + n) buf[pos - index] = p->ver[k];
        }
      for (int k = 0; k < 4; k++) {                       // CRC32: the 8th to 5th last bytes
        const size_t pos = g.gzLen - 8 + k;
        if (pos >= index && pos < index + n) buf[pos - index] = p->crc[k];
      }
      return n;
    });
  }
  res->addHeader("Content-Encoding", "gzip");
  res->addHeader("Cache-Control", html ? "no-store" : cache ? cacheFor(req) : "no-store");
  res->addHeader("Vary", "Accept-Encoding");
  req->send(res);
}

// ---- taking turns (WEBUI_MAX_SENDING) -----------------------------------------------
// An answer on the wire holds a send buffer and its packets until the browser acknowledges
// them (~1-3 KB each on the ESP8266, for seconds on a slow link). A page load asks for
// several files at once, two browsers twice that, so the larger answers take turns: the
// rest wait here, paused (the request stays, its answer isn't built yet), and the loop
// starts the next as each finishes (its connection closes). The ESP8266 runs web callbacks
// and the loop on one thread, so the loop may send; ESP32 projects leave this off.
static void sendBusy(AsyncWebServerRequest *r);
static bool inFlight(const AsyncWebServerRequest *r);
static void turnNote(const String &line) { devlog::add("web", line.c_str()); if (devlog::on()) appNote("web: " + line); }
#if WEBUI_MAX_SENDING > 0
struct Turn { const void *req; uint32_t at; };
static Turn s_sending[WEBUI_MAX_SENDING];
struct Waiting { AsyncWebServerRequestPtr req; std::function<void(AsyncWebServerRequest *)> fn; uint32_t at; };
static Waiting s_waiting[WEBUI_TURN_QUEUE];
static int s_waitHead = 0, s_waitCount = 0;
static uint32_t s_waitedMost = 0, s_turnNoted = 0, s_turnFull = 0;
static constexpr uint32_t TURN_MAX_MS = 10000;   // a turn not finished by then is taken as over

// Room to start an answer: above the "busy" limits, or nothing at all is being sent (then the
// waiting requests themselves are what holds the memory, and one has to go first).
static bool roomToSend() {
  if (memFree() >= WEBUI_LOW_FREE && memBlock() >= WEBUI_LOW_BLOCK) return true;
  const uint32_t now = millis();
  for (auto &t : s_sending) if (t.req && now - t.at <= TURN_MAX_MS) return false;
  return memBlock() >= WEBUI_LOW_BLOCK;
}
static bool takeTurn(const void *r) {
  const uint32_t now = millis();
  for (auto &t : s_sending)
    if (!t.req || now - t.at > TURN_MAX_MS) { t.req = r; t.at = now; return true; }
  return false;
}
static void turnDone(const void *r) {
  for (auto &t : s_sending) if (t.req == r) t.req = nullptr;
}
static void turnsLoop() {
  const uint32_t now = millis();
  while (s_waitCount) {
    Waiting &w = s_waiting[s_waitHead];
    auto req = w.req.lock();                  // empty: the browser gave up waiting
    if (req && now - w.at > WEBUI_TURN_WAIT_MS) { sendBusy(req.get()); req.reset(); }
    if (req && (!roomToSend() || !takeTurn(req.get()))) break;   // wait for a turn, and for memory
    auto fn = std::move(w.fn);
    const uint32_t waited = now - w.at;
    w.req.reset(); w.fn = nullptr;
    s_waitHead = (s_waitHead + 1) % WEBUI_TURN_QUEUE; s_waitCount--;
    if (!req) continue;
    fn(req.get());
    // The longest wait so far, noted when it grows by half a second (at most every 10 s).
    if (waited > s_waitedMost + 500 && (!s_turnNoted || now - s_turnNoted > 10000)) {
      s_waitedMost = waited; s_turnNoted = now | 1;
      turnNote("longest wait for a turn now " + String(waited) + " ms (" + String(req->url()) + ")");
    }
  }
}
#else
static void turnDone(const void *) {}
static void turnsLoop() {}
#endif

void sendInTurn(AsyncWebServerRequest *r, std::function<void(AsyncWebServerRequest *)> fn) {
#if WEBUI_MAX_SENDING > 0
  // A turn is given back when the request ends, which only guard() sees. A request on a server
  // of the project's own doesn't pass it, so its turn would stay taken for TURN_MAX_MS and the
  // third page in 10 s got "busy": those go out straight away.
  if (!inFlight(r)) { fn(r); return; }
  if (!s_waitCount && roomToSend() && takeTurn(r)) { fn(r); return; }
  if (s_waitCount >= WEBUI_TURN_QUEUE) {
    s_turnFull++;
    if (!s_turnNoted || millis() - s_turnNoted > 10000) {
      s_turnNoted = millis() | 1;
      turnNote("busy (503) to GET " + r->url() + ": " + String(WEBUI_TURN_QUEUE) + " answers already waiting (" +
               String(s_turnFull) + " so far)");
    }
    sendBusy(r);
    return;
  }
  Waiting &w = s_waiting[(s_waitHead + s_waitCount) % WEBUI_TURN_QUEUE];
  w.req = r->pause(); w.fn = std::move(fn); w.at = millis();
  s_waitCount++;
#else
  fn(r);
#endif
}

void sendProgmem(AsyncWebServerRequest *r, const char *type, const char *data, bool cache) {
  sendInTurn(r, [type, data, cache](AsyncWebServerRequest *q) { sendProgmemNow(q, type, data, cache); });
}
void sendPage(AsyncWebServerRequest *r, const char *html) { sendProgmem(r, "text/html", html, false); }
void sendGzip(AsyncWebServerRequest *r, const char *type, const char *plain, const GzAsset &gz, bool cache) {
  const GzAsset *g = &gz;
  sendInTurn(r, [type, plain, g, cache](AsyncWebServerRequest *q) { sendGzipNow(q, type, plain, *g, cache); });
}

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
  const String name = downloadAs;
  sendInTurn(r, [st, type, name](AsyncWebServerRequest *q) {
  AsyncWebServerResponse *res = q->beginChunkedResponse(type, [st](uint8_t *buf, size_t max, size_t) -> size_t {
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
    return n;
  });
  if (name.length()) res->addHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
  res->addHeader("Cache-Control", "no-store");
  q->send(res);
  });
}

void sendJson(AsyncWebServerRequest *r, const String &j) { sendJson(r, String(j)); }
// A JSON just made (a temporary): the answer sends from that String itself, not a copy of
// it, and takes its turn like a file (its send buffers are the same size).
void sendJson(AsyncWebServerRequest *r, String &&j) {
  auto s = std::make_shared<String>(std::move(j));
  sendInTurn(r, [s](AsyncWebServerRequest *q) {
    AsyncWebServerResponse *res = q->beginResponse("application/json", s->length(),
        [s](uint8_t *buf, size_t maxLen, size_t index) -> size_t {
          const size_t n = std::min(maxLen, (size_t)s->length() - index);
          memcpy(buf, s->c_str() + index, n);
          return n;
        });
    res->addHeader("Cache-Control", "no-store");
    q->send(res);
  });
}

void sendResult(AsyncWebServerRequest *r, const String &err, const String &okJson) {
  if (err.length()) r->send(400, "text/plain", err);
  else if (okJson.length()) sendJson(r, okJson);
  else r->send(200, "text/plain", "ok");
}

void factoryReset() {
  static const char *const NAMESPACES[] = { "net", "auth", "ui", WEBUI_APP_NAMESPACES };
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

void loop() {
  restarts::loop();
  net::loop();
  ota::loop(s_started);
  auth::loop();
  if (s_factoryResetAt && (int32_t)(millis() - s_factoryResetAt) >= 0) factoryReset();
  turnsLoop();
}

// ---- status -------------------------------------------------------------------------

static String statusJson() {
  const bool wl = net::wifiLinked();
  String j;
  j.reserve(1200);                 // the whole answer, with the project's part, in one piece
  j = "{";
  j += "\"fw\":\"" FW_VERSION "\",";
  j += "\"board\":\"" + net::jsonEscape(BOARD_NAME) + "\",";
  j += "\"mode\":\"" + String(net::modeName()) + "\",";
  j += "\"ssid\":\"" + net::jsonEscape(net::savedSsid()) + "\",";
  j += "\"backup\":\"" + net::jsonEscape(net::backupSsid()) + "\",";
  // Whether a password is saved, never the password: the Network page shows "Unchanged".
  j += "\"passSet\":" + String(net::savedPass().length() ? "true" : "false") +
       ",\"backupPassSet\":" + String(net::backupPass().length() ? "true" : "false") + ",";
  j += "\"active\":\"" + net::jsonEscape(net::activeSsid()) + "\",\"onBackup\":" + String(net::onBackup() ? "true" : "false") + ",";
  j += "\"hotspot\":\"" + net::hotspotSsid() + "\",";
  j += "\"host\":\"" + net::hostname() + "\",";
  { const String f = appHostnameFixed(); if (f.length()) j += "\"hostFixed\":\"" + net::jsonEscape(f) + "\","; }
  j += "\"ip\":\"" + net::ip().toString() + "\",";
  j += "\"linked\":" + String(wl ? "true" : "false") + ",";
  j += "\"rssi\":" + String(net::rssi()) + ",";
  if (wl) j += "\"bssid\":\"" + WiFi.BSSIDstr() + "\",\"channel\":" + String(WiFi.channel()) + ",";
  j += "\"eth\":{\"ok\":" + String(eth::started() ? "true" : "false") + ",\"link\":" + String(eth::linkUp() ? "true" : "false") +
       ",\"ip\":\"" + (eth::hasIp() ? eth::ip().toString() : String()) + "\",\"speed\":" + String(eth::speedMbps()) +
       ",\"full\":" + String(eth::fullDuplex() ? "true" : "false") + ",\"mac\":\"" + eth::mac() + "\"},";
  j += "\"closesIn\":" + String(net::hotspotClosesIn()) + ",";
  j += "\"uptime\":" + String(millis() / 1000) + ",";
  j += "\"heap\":" + String(memFree());
  appStatus(j);
  return j + "}";
}

static String meJson(AsyncWebServerRequest *r) {
  const auth::Who who = auth::whoIs(r);
  String j = "{\"role\":\"" + String(auth::roleName(who.role)) + "\",";
  j += "\"adminSet\":" + String(auth::adminSet() ? "true" : "false") + ",";
  j += "\"button\":" + String(auth::hasButton() ? "true" : "false");
  if (who.role == auth::Role::Admin) j += ",\"sessions\":" + String(auth::sessionCount());
  appMe(j, who);
  return j + "}";
}

// ---- captive portal ----------------------------------------------------------------

// Captive-portal check URLs used by phones and laptops. In hotspot mode each gets an
// immediate redirect to the setup page (a non-"success" answer is what makes the OS
// show its "Sign in to network" prompt).
static const char *const PROBE_PATHS[] = {
  "/generate_204", "/gen_204",                          // Android / Chrome
  "/hotspot-detect.html", "/library/test/success.html", // Apple
  "/connecttest.txt", "/ncsi.txt", "/redirect",         // Windows
  "/canonical.html", "/success.txt",                    // Firefox, Ubuntu
};

static void redirectToPortal(AsyncWebServerRequest *r) {
  AsyncWebServerResponse *res = r->beginResponse(302, "text/html",
      "<html><body><a href='http://192.168.4.1/'>" APP_NAME " setup</a></body></html>");
  res->addHeader("Location", "http://" + net::ip().toString() + "/");
  res->addHeader("Cache-Control", "no-store");
  r->send(res);
}

// ---- access control -------------------------------------------------------------------

static bool isProbe(const String &url) {
  for (const char *p : PROBE_PATHS) if (url == p) return true;
  return false;
}

static Need needFor(const String &url) {
  if (url == "/login" || url == "/setup" || url == "/touch.css" || url == "/theme.css" || url == "/webui.js" ||
      url == "/nav.js" || url == "/restore.js" || isProbe(url)) return Need::Public;
  if (url == "/api/me" || url == "/api/setup" || url == "/api/setup/restore" || url == "/api/logout" ||
      url == "/api/login" || url == "/api/login/names" || url == "/api/login/approve") return Need::Public;
  if (url == "/network" || url == "/update" || url.startsWith("/api/fw") || url == "/api/status" ||
      url == "/api/scan" || url == "/api/wifi" || url == "/api/hostname" || url == "/api/forget" || url == "/api/ip" ||
      url == "/api/restart" || url == "/api/backup" || url.startsWith("/api/restore") ||
      url == "/api/settings/ui" || url.startsWith("/api/settings/icon") || url.startsWith("/api/users/")) return Need::Admin;
  if (url == "/favicon.ico" || url == "/tab-32.png" || url == "/tab-48.png" || url == "/manifest.json" ||
      url.startsWith("/icon-")) return Need::Public;
  return appNeed(url);
}

// Checks every request; calls next() only if this browser may see it.
// Memory: whenever the lowest free memory so far drops by 8 KB or more, note which
// request was being handled (or had just been), so a sudden drop can be traced.
static void guardInner(AsyncWebServerRequest *r, ArMiddlewareNext next);
// Below 12 KB every further 1 KB is noted too (at most every 10 s), so the log keeps up with
// the "lowest free memory" the Update page shows.
static uint32_t s_lowNoted = 0, s_lowNotedAt = 0;
static void lowCheck(AsyncWebServerRequest *r, const char *when) {
  const uint32_t m = memLowest();
  if (!s_lowNoted) s_lowNoted = m;
  const bool big = m + 8192 <= s_lowNoted;
  const bool low = m < 12288 && m + 1024 <= s_lowNoted && (!s_lowNotedAt || millis() - s_lowNotedAt > 10000);
  if (!big && !low) return;
  s_lowNoted = m; s_lowNotedAt = millis() | 1;
  const String line = "lowest now " + String(m / 1024) + " KB (free " + String(memFree() / 1024) + " KB), " +
                     when + " " + String(r->methodToString()) + " " + r->url();
  devlog::add("memory", line.c_str());
  if (devlog::on()) appNote("memory: " + line);   // without a device log, add() passed it on
}

// Requests being answered right now (for memory notes: a page load is several at once).
// An entry ends when its connection closes, or after 10 s at the latest.
struct Flight { const void *req; uint32_t at; char what[44]; };
static Flight s_flight[8];
static portMUX_TYPE s_flightMux = portMUX_INITIALIZER_UNLOCKED;
static constexpr uint32_t FLIGHT_MAX_MS = 10000;

static bool inFlight(const AsyncWebServerRequest *r) {
  for (auto &f : s_flight) if (f.req == r) return true;
  return false;
}
static void flightAdd(AsyncWebServerRequest *r) {
  char w[44];
  snprintf(w, sizeof(w), "%s %s", r->methodToString(), r->url().c_str());
  const uint32_t now = millis();
  portENTER_CRITICAL(&s_flightMux);
  int k = 0;
  for (int i = 0; i < 8; i++) {
    if (!s_flight[i].req || now - s_flight[i].at > FLIGHT_MAX_MS) { k = i; break; }
    if ((int32_t)(s_flight[i].at - s_flight[k].at) < 0) k = i;   // all busy: reuse the oldest
  }
  s_flight[k].req = r; s_flight[k].at = now;
  memcpy(s_flight[k].what, w, sizeof(w));
  portEXIT_CRITICAL(&s_flightMux);
  r->onDisconnect([r]() {
    portENTER_CRITICAL(&s_flightMux);
    for (auto &f : s_flight) if (f.req == r) f.req = nullptr;
    portEXIT_CRITICAL(&s_flightMux);
    turnDone(r);                                   // its turn (WEBUI_MAX_SENDING) is free
  });
}

String requestsNow() {
  Flight copy[8];
  portENTER_CRITICAL(&s_flightMux);
  memcpy(copy, s_flight, sizeof(copy));
  portEXIT_CRITICAL(&s_flightMux);
  const uint32_t now = millis();
  String o;
  for (auto &f : copy) {
    if (!f.req || now - f.at > FLIGHT_MAX_MS) continue;
    if (o.length()) o += ", ";
    o += String(f.what) + " (" + String(now - f.at) + " ms)";
  }
  return o;
}

// Too little memory to answer safely: "busy" (a few bytes) rather than start a response
// that may not fit. Noted at most every 10 s.
static uint32_t s_busyNoted = 0, s_busyCount = 0;
// A page or file (a GET outside /api/) isn't refused when taking turns is on: its answer waits
// for a turn and for memory instead (sendInTurn), since a refused stylesheet or script leaves
// the page broken for good.
static bool tooLow(AsyncWebServerRequest *r) {
  memLowest();                                  // the ESP8266's "lowest" counts this moment too
  const uint32_t f = memFree(), b = memBlock();
  if (f >= WEBUI_LOW_FREE && b >= WEBUI_LOW_BLOCK) return false;
  if (WEBUI_MAX_SENDING > 0 && r->method() == HTTP_GET && !r->url().startsWith("/api/")) return false;
  s_busyCount++;
  if (!s_busyNoted || millis() - s_busyNoted > 10000) {
    s_busyNoted = millis() | 1;
    const String line = "busy (503) to " + String(r->methodToString()) + " " + r->url() + ": free " + String(f / 1024) +
                        " KB, block " + String(b / 1024) + " KB (" + String(s_busyCount) + " so far)";
    devlog::add("memory", line.c_str());
    if (devlog::on()) appNote("memory: " + line);   // without a device log, add() passed it on
  }
  sendBusy(r);
  return true;
}
static void sendBusy(AsyncWebServerRequest *r) {
  AsyncWebServerResponse *res = r->beginResponse(503, "text/plain", "Busy: try again in a moment.");
  res->addHeader("Retry-After", "1");
  r->send(res);
}

// The web server's own task (async_tcp, 16 KB of stack by default): the least it has
// had spare so far. Noted, with the request just handled, whenever that drops by 256
// bytes or more, to see what a smaller stack would leave (sign-ins hash passwords there).
static uint32_t s_stackNoted = 0;
#if WEBUI_ESP8266
uint32_t webStackSpare() { return 0; }             // callbacks run on the one stack; not tracked
static void stackCheck(AsyncWebServerRequest *) {}
#else
uint32_t webStackSpare() {
  static TaskHandle_t t = nullptr;
  if (!t) t = xTaskGetHandle("async_tcp");
  return t ? uxTaskGetStackHighWaterMark(t) : 0;   // bytes on the ESP32
}
static void stackCheck(AsyncWebServerRequest *r) {
  const uint32_t s = webStackSpare();
  if (!s || (s_stackNoted && s + 256 > s_stackNoted)) return;
  s_stackNoted = s;
  const String line = "web task stack: " + String(CONFIG_ASYNC_TCP_STACK_SIZE - s) + " of " +
                      String(CONFIG_ASYNC_TCP_STACK_SIZE) + " bytes used at most, after " +
                      String(r->methodToString()) + " " + r->url();
  devlog::add("memory", line.c_str());
  if (devlog::on()) appNote("memory: " + line);   // without a device log, add() passed it on
}
#endif

static void guard(AsyncWebServerRequest *r, ArMiddlewareNext next) {
  flightAdd(r);
  if (tooLow(r)) return;
  lowCheck(r, "before");
  guardInner(r, next);
  lowCheck(r, "during");
  stackCheck(r);
}

static void guardInner(AsyncWebServerRequest *r, ArMiddlewareNext next) {
  const String url = r->url();
  const Need need = needFor(url);
  if (need == Need::Public) { next(); return; }
  const bool api = url.startsWith("/api/");
  if (!auth::adminSet()) {                       // first run: set up the admin password
    if (api) r->send(401, "text/plain", "Set up the admin password first.");
    else redirect(r, "/setup");
    return;
  }
  const auth::Role role = auth::roleOf(r);
  if (role == auth::Role::Admin || (role == auth::Role::User && need == Need::User)) { next(); return; }
  if (api) r->send(role == auth::Role::None ? 401 : 403, "text/plain",
                   role == auth::Role::None ? "Please sign in." : "Admin sign-in needed.");
  else if (role == auth::Role::User) redirect(r, "/");          // another account on an admin page
  else redirect(r, "/login?next=" + url);
}

// ---- routes ----------------------------------------------------------------------------

static void addAssetRoutes() {
  s_server.on("/touch.css", HTTP_GET, [](AsyncWebServerRequest *r) { sendGzip(r, "text/css", TOUCH_CSS, TOUCH_CSS_GZ, true); });
  s_server.on("/webui.js", HTTP_GET, [](AsyncWebServerRequest *r) { sendGzip(r, "text/javascript", WEBUI_JS, WEBUI_JS_GZ, true); });
  s_server.on("/nav.js", HTTP_GET, [](AsyncWebServerRequest *r) { sendProgmem(r, "text/javascript", WEBUI_NAV_JS, true); });
  // restore.js carries each project's own pieces (WEBUI_RESTORE_APP_JS...), so it can't
  // be gzipped here once for all projects; it's only fetched on the Update page.
  s_server.on("/restore.js", HTTP_GET, [](AsyncWebServerRequest *r) { sendProgmem(r, "text/javascript", WEBUI_RESTORE_JS, true); });
  // Accent colour: a tiny stylesheet after /touch.css, not cached, so a new colour
  // shows on the next page load.
  s_server.on("/theme.css", HTTP_GET, [](AsyncWebServerRequest *r) {
    sendInTurn(r, [](AsyncWebServerRequest *q) {
      AsyncWebServerResponse *res = q->beginResponse(200, "text/css",
          s_accent.length() ? ":root{--accent:" + s_accent + "}" : String(""));
      res->addHeader("Cache-Control", "no-cache");
      q->send(res);
    });
  });
  s_server.on("/api/settings/ui", HTTP_GET, [](AsyncWebServerRequest *r) {
    sendJson(r, "{\"accent\":\"" + (s_accent.length() ? s_accent : String(WEBUI_ACCENT)) + "\",\"default\":\"" WEBUI_ACCENT "\"}");
  });
  s_server.on("/api/settings/ui", HTTP_POST, [](AsyncWebServerRequest *r) {
    String c = formArg(r, "accent"); c.toLowerCase();
    bool ok = c.length() == 7 && c[0] == '#';
    for (int i = 1; ok && i < 7; i++) ok = isxdigit((unsigned char)c[i]);
    if (c == WEBUI_ACCENT || c.isEmpty()) { s_accent = ""; s_ui.remove("accent"); }
    else if (!ok) { r->send(400, "text/plain", "Use a colour like #4395d1."); return; }
    else { s_accent = c; s_ui.putString("accent", c); }
    r->send(200, "text/plain", "ok");
  });
}

static void addAuthRoutes() {
  s_server.on("/login", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!auth::adminSet()) redirect(r, "/setup");
    else if (auth::whoIs(r).role != auth::Role::None) redirect(r, "/");   // already signed in (e.g. a home-screen icon saved here)
    else sendPage(r, WEBUI_LOGIN_PAGE);
  });
  s_server.on("/setup", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (auth::adminSet()) redirect(r, "/login"); else sendPage(r, WEBUI_SETUP_PAGE);
  });
  s_server.on("/api/login/names", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, users::namesJson()); });
  // Sign-in by approval at the device (WEBUI_APPROVAL). Before "/api/login", which
  // also matches "/api/login/...".
  s_server.on("/api/login/approve", HTTP_POST, [](AsyncWebServerRequest *r) {
    String id, e = auth::approvalStart(id);
    if (e.length()) r->send(400, "text/plain", e); else sendJson(r, "{\"id\":\"" + id + "\"}");
  });
  s_server.on("/api/login/approve", HTTP_GET, [](AsyncWebServerRequest *r) {
    // The id comes in the address (?id=...), not a form body.
    String cookie, st = auth::approvalPoll(r->hasParam("id") ? r->getParam("id")->value() : String(), cookie);
    AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", st);
    res->addHeader("Cache-Control", "no-store");
    if (cookie.length()) res->addHeader("Set-Cookie", cookie);
    r->send(res);
  });
  // Before /api/setup: a plain "/api/setup" handler also matches "/api/setup/...".
  s_server.on("/api/setup/restore", HTTP_POST, [](AsyncWebServerRequest *r) {
    AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", "ok");
    String e = auth::setupFromBackup(formArg(r, "admin"), res);
    if (e.length()) { delete res; r->send(400, "text/plain", e); } else r->send(res);
  });
  s_server.on("/api/setup", HTTP_POST, [](AsyncWebServerRequest *r) {
    AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", "ok");
    String e = auth::setupAdmin(formArg(r, "pw"), res);
    if (e.length()) { delete res; r->send(400, "text/plain", e); } else r->send(res);
  });
  s_server.on("/api/login", HTTP_POST, [](AsyncWebServerRequest *r) {
    auth::Role role = auth::Role::None;
    AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", "ok");
    String e = auth::login(formArg(r, "name"), formArg(r, "pw"), res, role);
    if (e.length()) { delete res; r->send(400, "text/plain", e); return; }
    res->addHeader("X-Role", auth::roleName(role));
    r->send(res);
  });
  s_server.on("/api/logout", HTTP_POST, [](AsyncWebServerRequest *r) {
    AsyncWebServerResponse *res = r->beginResponse(200, "text/plain", "ok");
    auth::logout(r, res);
    r->send(res);
  });
  // After any project /api/me/... routes (start() runs after the project's): a plain
  // "/api/me" handler also matches "/api/me/...".
  s_server.on("/api/me", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, meJson(r)); });
  s_server.on("/api/users/admin", HTTP_POST, [](AsyncWebServerRequest *r) {
    sendResult(r, auth::changeAdminPassword(formArg(r, "current"), formArg(r, "next")));
  });
  s_server.on("/api/users/signoutall", HTTP_POST, [](AsyncWebServerRequest *r) {
    auth::signOutAll();
    appSignedOut(-1);            // open pages and devices must sign in again too
    r->send(200, "text/plain", "ok");
  });
  s_server.on("/api/users/factoryreset", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (formArg(r, "confirm") != "RESET") { r->send(400, "text/plain", "Type RESET to confirm."); return; }
    r->send(200, "text/plain", "ok");
    s_factoryResetAt = millis() + 1500;   // after the reply has gone out
  });
  s_server.on("/api/restart", HTTP_POST, [](AsyncWebServerRequest *r) {
    r->send(200, "text/plain", "ok");
    restarts::because("Restart button");
    ota::scheduleRestart(800);
  });
}

// The backup is one JSON file. Restore happens in the browser (/restore.js), which
// sends the file's parts back through the normal settings APIs, plus
// /api/restore/secrets for the network and password entries.
// Sent in pieces (sendPieces): the device's part, then the project's (appBackupPiece),
// then the secrets and the closing brace.
static bool backupPiece(int i, String &j, bool secrets, int &app) {
  if (i == 0) {
    j = "{\"app\":\"" APP_NAME "\",\"format\":" WEBUI_BACKUP_FORMAT;
    j += ",\"fw\":\"" FW_VERSION "\",\"host\":\"" + net::jsonEscape(net::hostname()) + "\"";
    j += ",\"accent\":\"" + s_accent + "\"";
    j += ",\"ip\":" + net::ipBackupJson();     // fixed addresses (by network name)
    return true;
  }
  if (app >= 0) {
    if (appBackupPiece(app, j, secrets)) { app++; return true; }
    app = -1;
  }
  if (app == -1) {
    app = -2;
    if (secrets) {
      j = ",\"secrets\":{\"ssid\":\"" + net::jsonEscape(net::savedSsid()) + "\",\"pass\":\"" +
          net::jsonEscape(net::savedPass()) + "\",\"ssid2\":\"" + net::jsonEscape(net::backupSsid()) + "\",\"pass2\":\"" +
          net::jsonEscape(net::backupPass()) + "\",\"admin\":\"" + auth::adminHash() + "\"}";
    }
    j += "}";
    return true;
  }
  return false;
}

static void addFirmwareRoutes() {
  s_server.on("/update", HTTP_GET, [](AsyncWebServerRequest *r) { sendPage(r, WEBUI_FIRMWARE_PAGE); });
  // The device log (Update page)
  s_server.on("/api/fw/log", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, devlog::json()); });
#if !WEBUI_ESP8266
  // The last crash's full report (core dump), to read with the build's .elf and esp-coredump.
  s_server.on("/api/fw/coredump", HTTP_GET, [](AsyncWebServerRequest *r) {
    size_t addr, size;
    if (!restarts::dump(addr, size)) { r->send(404, "text/plain", "No crash report stored."); return; }
    AsyncWebServerResponse *res = r->beginResponse("application/octet-stream", size,
      [addr, size](uint8_t *buf, size_t max, size_t index) -> size_t {
        size_t n = size - index; if (n > max) n = max; if (n > 1024) n = 1024;
        return esp_flash_read(NULL, buf, addr + index, n) == ESP_OK ? n : 0;
      });
    res->addHeader("Content-Disposition", "attachment; filename=\"crash-report-" FW_VERSION ".bin\"");
    r->send(res);
  });
#endif
  s_server.on("/api/fw", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, ota::infoJson()); });
  s_server.on("/api/fw/rollback", HTTP_POST, [](AsyncWebServerRequest *r) {
    String e = ota::rollBackNow();
    if (e.isEmpty()) r->send(200, "text/plain", "ok");
    else r->send(400, "text/plain", e);
  });
  // Firmware upload: the body arrives in chunks via the upload callback;
  // the request callback runs once at the end and sends the verdict.
  s_server.on("/api/fw/upload", HTTP_POST,
    [](AsyncWebServerRequest *r) {
      if (s_uploadError.length()) r->send(400, "text/plain", s_uploadError);
      else if (!s_uploadDone) r->send(400, "text/plain", "No firmware file received.");
      else { r->send(200, "text/plain", "ok"); restarts::because("Update"); ota::scheduleRestart(); }
    },
    [](AsyncWebServerRequest *r, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (index == 0) {
        s_uploadDone = false;
        // Upload chunks can arrive before the access check runs, so check here too.
        s_uploadError = auth::roleOf(r) == auth::Role::Admin
            ? ota::uploadStart(filename, r->contentLength())
            : String("Admin sign-in needed.");
        if (s_uploadError.isEmpty()) { s_updating = true; appUpdating(true); }
      }
      if (s_uploadError.length()) return;            // ignore the rest of a rejected file
      if (len) s_uploadError = ota::uploadChunk(data, len, index);
      if (s_uploadError.isEmpty() && final) {
        s_uploadError = ota::uploadFinish();
        s_uploadDone = s_uploadError.isEmpty();
      }
      if (s_uploadError.length()) {
        ota::uploadAbort();
        if (s_updating) { s_updating = false; appUpdating(false); }
      }
    });
  s_server.on("/api/backup", HTTP_GET, [](AsyncWebServerRequest *r) {
    const bool secrets = r->hasParam("secrets") && r->getParam("secrets")->value() == "1";
    auto app = std::make_shared<int>(0);
    sendPieces(r, "application/json", [secrets, app](int i, String &out) { return backupPiece(i, out, secrets, *app); },
               net::hostname() + "-backup.json");
  });
  s_server.on("/api/restore/secrets", HTTP_POST, [](AsyncWebServerRequest *r) {
    String e;
    if (formArg(r, "admin").length()) e = auth::importAdminHash(formArg(r, "admin"));
    if (e.length()) { r->send(400, "text/plain", e); return; }
    if (formArg(r, "host").length() && !net::setHostname(formArg(r, "host"))) {
      r->send(400, "text/plain", "The backup's device name isn't valid."); return;
    }
    // Wi-Fi last: joining may move the device to another network.
    if (formArg(r, "ssid2").length()) net::requestBackup(formArg(r, "ssid2"), formArg(r, "pass2"));
    if (formArg(r, "ssid").length()) net::requestConnect(formArg(r, "ssid"), formArg(r, "pass"));
    r->send(200, "text/plain", "ok");
  });
}

static void addNetworkRoutes() {
  s_server.on("/network", HTTP_GET, [](AsyncWebServerRequest *r) { sendPage(r, WEBUI_NETWORK_PAGE); });
  s_server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, statusJson()); });
  s_server.on("/api/scan", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, net::scanJson()); });
  s_server.on("/api/wifi", HTTP_POST, [](AsyncWebServerRequest *r) {
    String ssid = formArg(r, "ssid"); ssid.trim();
    String pass = formArg(r, "pass");
    if (ssid.isEmpty() || ssid.length() > 32) { r->send(400, "text/plain", "Network name must be 1-32 characters."); return; }
    if (pass.length() && (pass.length() < 8 || pass.length() > 63)) {
      r->send(400, "text/plain", "Wi-Fi passwords are 8-63 characters (or blank for an open network)."); return;
    }
    if (formArg(r, "backup") == "1") {
      if (net::savedSsid().isEmpty()) { r->send(400, "text/plain", "Save the main network first."); return; }
      if (ssid == net::savedSsid()) { r->send(400, "text/plain", "That's the main network. Pick a different one for the backup."); return; }
      net::requestBackup(ssid, pass);
    } else {
      net::requestConnect(ssid, pass);
    }
    r->send(200, "text/plain", "ok");
  });
  s_server.on("/api/hostname", HTTP_POST, [](AsyncWebServerRequest *r) {
    const String fixed = appHostnameFixed();
    if (fixed.length()) r->send(400, "text/plain", fixed);
    else if (net::setHostname(formArg(r, "name"))) r->send(200, "text/plain", "ok");
    else r->send(400, "text/plain", "Use 1-32 letters, numbers or dashes (not at the start or end).");
  });
  s_server.on("/api/ip", HTTP_GET, [](AsyncWebServerRequest *r) { sendJson(r, net::ipJson()); });
  s_server.on("/api/ip", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (formArg(r, "reset") == "1") { net::clearFixedIps(); r->send(200, "text/plain", "ok"); return; }
    const String e = net::setFixedIp(formArg(r, "ssid"), formArg(r, "eth") == "1", formArg(r, "ip"), formArg(r, "gw"),
                                     formArg(r, "mask"), formArg(r, "dns"), formArg(r, "check") != "0",
                                     formArg(r, "now") != "0");
    if (e.length()) r->send(400, "text/plain", e); else r->send(200, "text/plain", "ok");
  });
  s_server.on("/api/forget", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (formArg(r, "backup") == "1") net::requestForgetBackup(); else net::requestForget();
    r->send(200, "text/plain", "ok");
  });
}

// ---- start-up -----------------------------------------------------------------------------

void begin() {
  restarts::begin();
  ota::begin();
  auth::begin();
  net::begin();
  s_ui.begin("ui", false);
  s_accent = s_ui.getString("accent", "");

#if WEBUI_TRIM_HEADERS
  // Each request keeps every header the browser sent (~1 KB) until it's answered; a page
  // load is ~10 requests at once. Keep only those read here (and WEBUI_KEEP_HEADERS).
  static AsyncHeaderFreeMiddleware s_headers;
  static const char *const KEEP[] = { "Host", "Cookie", "Accept", "Accept-Encoding", "Content-Type",
      "Content-Length", "Upgrade", "Connection", "Sec-WebSocket-Key", "Sec-WebSocket-Version",
      "Sec-WebSocket-Protocol", "Sec-WebSocket-Extensions", WEBUI_KEEP_HEADERS
#if CAPTIVE_DIAG
      "User-Agent",
#endif
  };
  for (const char *h : KEEP) if (h && *h) s_headers.keep(h);
  s_server.addMiddleware(&s_headers);
#endif
  // Diagnostic: log every request while the setup hotspot is up (-DCAPTIVE_DIAG=1).
  s_server.addMiddleware([](AsyncWebServerRequest *r, ArMiddlewareNext next) {
    if (CAPTIVE_DIAG && net::mode() == net::Mode::Hotspot) {
      String ua = r->hasHeader("User-Agent") ? r->getHeader("User-Agent")->value() : String("-");
      if (ua.length() > 70) ua = ua.substring(0, 70) + "...";
      Serial.printf("[%7.1fs] http: %s %s%s from %s [%s]\r\n", millis() / 1000.0,
                    r->methodToString(), r->host().c_str(), r->url().c_str(),
                    r->client()->remoteIP().toString().c_str(), ua.c_str());
    }
    next();
  });
  // RFC 8908 Captive Portal API: tell phones that ask that sign-in is needed, and where.
  s_server.addMiddleware([](AsyncWebServerRequest *r, ArMiddlewareNext next) {
    if (net::mode() == net::Mode::Hotspot && r->url() == "/" && r->hasHeader("Accept") &&
        r->getHeader("Accept")->value().indexOf("captive+json") >= 0) {
      String j = "{\"captive\":true,\"user-portal-url\":\"http://" + net::ip().toString() + "/\"}";
      AsyncWebServerResponse *res = r->beginResponse(200, "application/captive+json", j);
      res->addHeader("Cache-Control", "private, no-store");
      r->send(res);
      return;
    }
    next();
  });
  s_server.addMiddleware(guard);
}

void start() {
  addAssetRoutes();
  addIconRoutes();
  addAuthRoutes();
  addFirmwareRoutes();
  addNetworkRoutes();
  for (const char *path : PROBE_PATHS) {
    s_server.on(path, HTTP_ANY, [](AsyncWebServerRequest *r) {
      if (net::mode() == net::Mode::Hotspot) redirectToPortal(r);
      else r->send(404, "text/plain", "Not found");
    });
  }
  // Captive portal: in hotspot mode, anything else (phone "is there internet?" checks,
  // typed URLs) goes to the home page.
  s_server.onNotFound([](AsyncWebServerRequest *r) {
    if (net::mode() == net::Mode::Hotspot) redirectToPortal(r);
    else r->send(404, "text/plain", "Not found");
  });
  s_server.begin();
  s_started = true;
  Serial.printf("[%7.1fs] web: server started on port 80\r\n", millis() / 1000.0);
}

}  // namespace webui
