// esp-webui-core plain example: Wi-Fi, sign-in, updates and the one plain page, with a
// Status line and a section of the project's own.
// The library sits in src/webui (a git submodule in a real project).
// SPDX-License-Identifier: GPL-3.0-or-later
#include "app_config.h"
#include "board.h"
#include "src/webui/webui.h"
#include "src/webui/plain.h"

static bool s_led = false;

void plain::appRows(String &html) { html += row("Light", s_led ? "on" : "off"); }

bool plain::appSection(int i, String &html) {
  if (i) return false;
  html = F("<section><h2>Light</h2><form method=post action=/light><button>Switch</button></form></section>");
  return true;
}

void plain::appRoutes(AsyncWebServer &s) {
  s.on("/light", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (plain::isAdmin(r)) {
      s_led = !s_led;
      digitalWrite(LED_BUILTIN, s_led ? LOW : HIGH);
      plain::note(s_led ? "Light on." : "Light off.");
    }
    plain::done(r);
  });
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.begin(115200);
  Serial.printf("\r\n" APP_BANNER "  |  " BOARD_NAME "\r\n");
  webui::begin();
  plain::begin();
}

void loop() {
  webui::loop();
  delay(20);               // not shorter: see the README
}
