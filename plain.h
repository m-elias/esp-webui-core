// esp-webui-core (plain version) — the one plain page: status, log, firmware upload, name, Wi-Fi.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Inline style, one request per page load, nothing that refreshes by itself. Rules: DESIGN.md,
// "The plain page". The project adds its own rows, sections and routes with the hooks below.
//
// The server runs only while it may be needed, and is removed (with its routes) otherwise:
//  - until an admin password is set,
//  - for the first WEBUI_PAGE_START_MS after start-up (10 minutes),
//  - while the setup hotspot is open,
//  - while the project wants it (appWanted()), or after ask(true),
//  - and for WEBUI_PAGE_IDLE_MS after each visit (30 minutes).
#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>

namespace plain {

void begin();                       // in setup(), after webui::begin()
void loop();                        // called by webui::loop()
bool on();                          // the page can be opened now
void ask(bool on);                  // e.g. from an MQTT message: on for WEBUI_PAGE_IDLE_MS, or off

// ---- for the project's sections and routes ------------------------------------------
bool isAdmin(AsyncWebServerRequest *r);             // check it first in every route that changes something
void note(const String &text, bool bad = false);    // one message for the next page load
void done(AsyncWebServerRequest *r);                // back to the page (shows the note)
String esc(const String &s);                        // text into HTML, attributes included
String row(const char *name, const String &html);   // a line of a table; html isn't escaped

// ---- hooks (all optional; define them in the project) ---------------------------------
String appTitle();                                  // the heading. Default: the device name
void appRows(String &html);                         // more lines in Status: html += row("Fan", "running")
// The project's own sections, a piece at a time, after Status: "<section><h2>Broker</h2>...</section>".
// Only asked for when the admin is signed in. False when there are no more.
bool appSection(int i, String &html);
void appRoutes(AsyncWebServer &s);                  // added each time the server starts
// Keep the page on: a few words saying why ("broker gone"), or null. Asked twice a second.
const char *appWanted();
void appPage(bool on);                              // the page was turned on or off

}  // namespace plain
