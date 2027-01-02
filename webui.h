// esp-webui-core — the web server, sign-in checks and the shared routes.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// In the project's setup():          In loop():
//   ... the project's own begin()s     webui::loop();
//   webui::begin();                    ...
//   ... the project's routes on webui::server()
//   webui::start();
//
// webui::begin() starts firmware-update checks, sign-in and the network.
// webui::start() adds the shared routes (after the project's, so a project route
// like /api/me/password wins over the shared /api/me) and starts the server.
#pragma once
#include <Arduino.h>
#include <functional>
#include <ESPAsyncWebServer.h>
#include "auth.h"

namespace webui {

AsyncWebServer &server();
void begin();
void start();
void loop();
bool started();

// Who may open a URL. The shared pages and APIs are handled by the library;
// appNeed() decides the project's own (the default is Admin for everything else).
enum class Need { Public, User, Admin };   // User = any signed-in account, or the admin

// Erase every setting (the library's and WEBUI_APP_NAMESPACES) and restart.
void factoryReset();

// ---- helpers for the project's routes ---------------------------------------------
void sendPage(AsyncWebServerRequest *r, const char *html);              // no-store HTML from flash
void sendProgmem(AsyncWebServerRequest *r, const char *type, const char *data, bool cache);
// A gzipped copy of a file, made at build time by tools/gzip_assets.py (about a fifth
// of the bytes, so a page load holds far less memory). iconAt: where each ICONVER0
// sits in the gzipped bytes (stored uncompressed, so the icon version goes in as sent).
struct GzAsset { uint32_t srcLen, srcHash, gzLen; const uint8_t *gz; uint8_t icons; uint32_t iconAt[4]; };
// Sends the gzipped copy of `plain` if it matches (checked once) and the browser takes
// gzip, else `plain` as sendProgmem would. HTML is no-store, other files follow cache.
void sendGzip(AsyncWebServerRequest *r, const char *type, const char *plain, const GzAsset &gz, bool cache);
// A larger answer (a file from flash or LittleFS): fn builds and sends it when a turn is free
// (WEBUI_MAX_SENDING), straight away if taking turns is off. Until then the request waits,
// paused; after WEBUI_TURN_WAIT_MS it gets "busy". sendPage, sendProgmem, sendGzip, sendJson
// and sendPieces use it.
void sendInTurn(AsyncWebServerRequest *r, std::function<void(AsyncWebServerRequest *)> fn);
void sendJson(AsyncWebServerRequest *r, const String &json);
void sendJson(AsyncWebServerRequest *r, String &&json);        // a temporary: sent without a copy
// An answer sent in pieces, made one at a time as the connection takes them, so a long
// list never sits in memory whole. piece(i, out): fill out with piece i (it may stay
// empty), return false when there are no more. disposition: a download's file name, or null.
void sendPieces(AsyncWebServerRequest *r, const char *type, std::function<bool(int, String &)> piece,
                const String &downloadAs = String());
void sendResult(AsyncWebServerRequest *r, const String &err, const String &okJson = String());
void redirect(AsyncWebServerRequest *r, const String &to);
String formArg(AsyncWebServerRequest *r, const char *name);
int    intArg(AsyncWebServerRequest *r, const char *name, int def);
String accent();                    // "" = default
uint32_t iconVersion();             // changes with each icon upload; pages carry it as ?v=

// ---- icons (optional): the project's own PNGs ---------------------------------------
// Without them (and without an uploaded picture) there is no icon: browsers show
// their own blank one. Rules for drawing them: DESIGN.md.
struct Image { const uint8_t *data; size_t len; };
struct AppIcons {
  Image tab32, tab48;                 // browser tabs: the whole square may be used
  Image home180, home192, home512;    // home screens: subject inside the middle 80%, filled background
};

// ---- hooks: define any of these in the project (all optional) -----------------------
Need appNeed(const String &url);                  // the project's own pages and APIs
void appStatus(String &json);                     // add fields to /api/status: ",\"knob\":{...}"
void appMe(String &json, const auth::Who &who);   // add fields to /api/me
void appBackup(String &json, bool secrets);       // add the project's part to the backup file
// Or the project's part in pieces (each starting with ','), sent as they're made: piece i
// into out, false when done. Default: appBackup() as one piece.
bool appBackupPiece(int i, String &out, bool secrets);
void appSignedOut(int user);                      // sign-out: close live connections (-1 = everyone)
// A firmware upload started (true) or failed / was refused part-way (false); a finished
// one restarts the device. Runs on the web server's task: set a flag, don't draw here.
// Writing flash stalls PSRAM, so a screen fed from PSRAM (RGB panels) can scramble
// while an upload runs: blank it on true, bring it back on false.
void appUpdating(bool on);
// A line for the project's own log (e.g. Diagnostics); it is already on the serial
// port. With the device log on (WEBUI_LOG_LINES > 0) it gets only the memory notes;
// with it off, every note (Wi-Fi, updates, restarts, sign-ins, memory). May be called
// from any task, early in start-up too: keep it short and don't log from inside it.
void appNote(const String &line);
// The device name (<name>.local) is set by the project, e.g. from another of its settings:
// a sentence saying where it comes from. The Network page shows it in place of the name's
// Save button, and /api/hostname refuses. "" (the default) = the Network page sets it.
String appHostnameFixed();
// The setup hotspot's WPA2 password, e.g. one per device ("" = open). Default: WEBUI_HOTSPOT_PASS.
String appHotspotPassword();

// Memory figures for the internal heap that malloc/String/new use (8-bit). Not
// ESP.getFreeHeap() and friends: those count all internal memory, including memory
// only code can use, so they read 40-50 KB higher and missed real near-empty dips.
uint32_t memFree();
uint32_t memLowest();
uint32_t memBlock();
uint32_t webStackSpare();   // the least stack the web server's task (async_tcp) has had spare, bytes
// Web requests being answered right now, e.g. "GET /touch.css (120 ms), GET /api/presets (40 ms)"
// ("" if none): for memory notes, since a page load is several requests at once.
String requestsNow();
const AppIcons *appIcons();                       // the project's icons (default: none)
void appBeforeRestart();                          // just before any restart the library does (update,
                                                  // Wi-Fi change, restart button, factory reset): e.g.
                                                  // latch an output pin so it doesn't glitch

}  // namespace webui
