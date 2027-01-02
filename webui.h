// esp-webui-core (plain version) — start-up, helpers and hooks.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// In the project's setup():          In loop():
//   ... the project's own begin()s     webui::loop();
//   webui::begin();                    ...
//   plain::begin();                    delay(20);
//
// webui::begin() starts the restart record, updates, sign-in and the network.
// plain::begin() adds the one plain page (plain.h). Leave it out if the project has a page of its own.
#pragma once
#include <Arduino.h>
#include <functional>
#include <ESPAsyncWebServer.h>
#include "auth.h"

namespace webui {

void begin();
void loop();

// Erase every setting (the library's and WEBUI_APP_NAMESPACES) and restart.
void factoryReset();

// ---- helpers for the project's routes ---------------------------------------------
// An answer sent in pieces, made one at a time as the connection takes them, so a long
// page never sits in memory whole. piece(i, out): fill out with piece i (it may stay
// empty), return false when there are no more. downloadAs: a download's file name, or "".
void sendPieces(AsyncWebServerRequest *r, const char *type, std::function<bool(int, String &)> piece,
                const String &downloadAs = String());
void redirect(AsyncWebServerRequest *r, const String &to);
String formArg(AsyncWebServerRequest *r, const char *name);
int    intArg(AsyncWebServerRequest *r, const char *name, int def);

// ---- hooks: define any of these in the project (all optional) -----------------------
// A line for the project's own log; it is already on the serial port. Only with the device log
// off (WEBUI_LOG_LINES 0). Keep it short and don't log from inside it.
void appNote(const String &line);
// The device name (<name>.local) is set by the project, e.g. from another of its settings:
// a sentence saying where it comes from. The page then shows it and can't change it.
// "" (the default) = the page sets it.
String appHostnameFixed();
// The setup hotspot's WPA2 password, e.g. one per device ("" = open). Default: WEBUI_HOTSPOT_PASS.
String appHotspotPassword();
void appBeforeRestart();                          // just before any restart the library does (update,
                                                  // restart button, factory reset): e.g. latch an
                                                  // output pin so it doesn't glitch

// Memory figures (bytes).
uint32_t memFree();
uint32_t memLowest();       // the lowest seen at any check
uint32_t memBlock();

}  // namespace webui
