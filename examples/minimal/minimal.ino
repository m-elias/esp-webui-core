// esp-webui-core minimal example: the shared Wi-Fi, sign-in, Network and Update pages,
// plus a Status page and a Settings page made of the shared cards.
// The library sits in src/webui (a git submodule in a real project).
// SPDX-License-Identifier: GPL-3.0-or-later
#include "app_config.h"
#include "board.h"
#include "src/webui/webui.h"
#include "src/webui/pages.h"

static const char STATUS_PAGE[] PROGMEM = PAGE_HEAD("Status - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div id="msg" class="status"></div>
  <div class="card">)rawliteral" WEBUI_H2 R"rawliteral(Status</h2>
    <div class="status-item"><span>Uptime</span><span id="up">…</span></div>
  </div>
</div>
<script>
async function load(){ try{ const s=await (await fetch('/api/status')).json(); document.getElementById('up').textContent=s.uptime+' s'; }catch(e){} }
load(); setInterval(load,2000);
</script></body></html>)rawliteral";

static const char SETTINGS_PAGE[] PROGMEM = PAGE_HEAD("Settings - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div id="msg" class="status"></div>
  <div class="cards">)rawliteral"
  WEBUI_CARD_ACCENT WEBUI_CARD_ICON WEBUI_CARD_THIS_DEVICE WEBUI_CARD_SIGNED_IN WEBUI_CARD_ADMIN_PASSWORD WEBUI_CARD_DEVICE("")
  R"rawliteral(</div>)rawliteral" WEBUI_RECOVERY_INFO R"rawliteral(
</div></body></html>)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.printf("\r\n" APP_BANNER "  |  " BOARD_NAME "\r\n");
  webui::begin();
  webui::server().on("/", HTTP_GET, [](AsyncWebServerRequest *r) { webui::sendPage(r, STATUS_PAGE); });
  webui::server().on("/settings", HTTP_GET, [](AsyncWebServerRequest *r) { webui::sendPage(r, SETTINGS_PAGE); });
  webui::start();
}

void loop() {
  webui::loop();
#ifdef ESP8266
  delay(20);               // not shorter: see "The loop on the ESP8266" in the README
#else
  delay(2);
#endif
}
