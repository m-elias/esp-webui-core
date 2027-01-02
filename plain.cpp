// esp-webui-core (plain version) — the one plain page (see plain.h).
// SPDX-License-Identifier: GPL-3.0-or-later
#include "plain.h"
#include "webui.h"
#include "webui_config.h"
#include "net.h"
#include "ota.h"
#include "auth.h"
#include "devlog.h"
#include "restarts.h"
#include <ESP8266WiFi.h>

namespace plain {

static AsyncWebServer *s_srv = nullptr;
static AsyncHeaderFreeMiddleware s_headers;
static bool s_begun = false;
static uint32_t s_lastVisit = 0;        // 0 = none that keeps the page on
static uint32_t s_lastAny = 0;          // the last request, whatever ask() said since
static uint32_t s_askedAt = 0;          // ask(true): since when (0 = not asked)
static bool s_startOver = false;        // the start-up time has passed, or ask(false)
static String s_note;
static bool s_noteBad = false;
static String s_upErr;
static bool s_upDone = false;

// ---- hooks: the project's versions replace these --------------------------------

__attribute__((weak)) String appTitle() { return net::hostname(); }
__attribute__((weak)) void appRows(String &) {}
__attribute__((weak)) bool appSection(int, String &) { return false; }
__attribute__((weak)) void appRoutes(AsyncWebServer &) {}
__attribute__((weak)) const char *appWanted() { return nullptr; }
__attribute__((weak)) void appPage(bool) {}

// ---- helpers ----------------------------------------------------------------------

bool on() { return s_srv != nullptr; }
bool isAdmin(AsyncWebServerRequest *r) { return auth::adminSet() && auth::roleOf(r) == auth::Role::Admin; }
void note(const String &t, bool bad) { s_note = t; s_noteBad = bad; }
void done(AsyncWebServerRequest *r) { webui::redirect(r, "/"); }

String esc(const String &s) {
  String o; o.reserve(s.length() + 8);
  for (char c : s) {
    switch (c) {
      case '&': o += F("&amp;"); break;
      case '<': o += F("&lt;"); break;
      case '>': o += F("&gt;"); break;
      case '"': o += F("&quot;"); break;
      case '\'': o += F("&#39;"); break;
      default: o += c;
    }
  }
  return o;
}
String row(const char *k, const String &v) { return "<tr><th>" + String(k) + "</th><td>" + v + "</td></tr>"; }

static String kb(uint32_t b) { return String((b + 512) / 1024) + " KB"; }
static String upText(uint32_t s) {
  char b[24];
  if (s >= 86400) snprintf(b, sizeof b, "%lu d %lu h", (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24));
  else if (s >= 3600) snprintf(b, sizeof b, "%lu h %lu min", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60));
  else snprintf(b, sizeof b, "%lu min", (unsigned long)(s / 60));
  return b;
}

// ---- the page ---------------------------------------------------------------------

static const char STYLE[] PROGMEM =
  "body{font:16px/1.4 system-ui,sans-serif;margin:0 auto;max-width:640px;padding:12px;background:#f4f5f7;color:#1f2933}"
  "h1{font-size:22px;margin:4px 0 12px}h2{font-size:17px;margin:4px 0 8px}"
  "section{background:#fff;border-radius:8px;padding:10px 14px;margin:10px 0}"
  "table{border-collapse:collapse;width:100%}th,td{text-align:left;padding:4px 6px;border-bottom:1px solid #eef0f3;vertical-align:top;overflow-wrap:anywhere}"
  "th{color:#6b7280;font-weight:normal;width:38%}input{font:inherit;padding:7px;width:100%;box-sizing:border-box;margin:3px 0 8px;"
  "border:1px solid #cfd4da;border-radius:6px}button{font:inherit;padding:8px 14px;border:0;border-radius:6px;background:#2f6fb2;"
  "color:#fff;margin:2px 4px 2px 0}button.alt{background:#6b7280}"
  "pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:12px;margin:0}.note{padding:8px 12px;border-radius:6px;background:#dff3e4}"
  ".show{display:block;margin:-4px 0 8px;color:#6b7280;font-size:14px}.show input{width:auto;margin:0}"
  ".note.bad{background:#fbe0e0}.hint{color:#6b7280;font-size:13px;margin:0 0 6px}form{margin:0}";

// Ends every page: a "Show password" tick under each password field.
static const char PAGE_END[] PROGMEM =
  "<script>document.querySelectorAll('input[type=password]').forEach(function(i){var l=document.createElement('label'),"
  "c=document.createElement('input');c.type='checkbox';l.className='show';c.onchange=function(){i.type=c.checked?'text':'password'};"
  "l.appendChild(c);l.appendChild(document.createTextNode(' Show password'));i.parentNode.insertBefore(l,i.nextSibling)})</script></body></html>";

// The upload's progress, then a wait for the restart. Without scripts the form still posts.
static const char UPLOAD_JS[] PROGMEM =
  "<script>(function(){var f=document.getElementById('fw'),m=document.getElementById('fwm'),"
  "d=sessionStorage.getItem('fwdone');function s(t,bad){m.hidden=false;m.className=bad?'note bad':'note';m.textContent=t}"
  "if(d){sessionStorage.removeItem('fwdone');s('Update done: now running '+d+'.')}"
  "f.onsubmit=function(e){e.preventDefault();var b=f.querySelector('button'),x=new XMLHttpRequest();b.disabled=true;"
  "s('Uploading: 0 %');x.upload.onprogress=function(e){if(e.lengthComputable)s('Uploading: '+Math.floor(e.loaded*100/e.total)+' %')};"
  "x.onload=function(){if(x.status!=200){s(x.responseText||'The update failed.',1);b.disabled=false;return}"
  "s('Installed. Restarting: this page reloads when the device is back.');var t=Date.now();"
  "setTimeout(function p(){var y=new XMLHttpRequest();y.open('GET','/up?'+Date.now());y.timeout=3000;"
  "y.onload=function(){if(y.status==200){sessionStorage.setItem('fwdone',y.responseText);location.replace('/')}else setTimeout(p,2000)};"
  "y.onerror=y.ontimeout=function(){if(Date.now()-t>120000)s('No answer after 2 minutes: open this page again in a moment.',1);else setTimeout(p,2000)};"
  "y.send()},5000)};x.onerror=function(){s('The upload stopped. Check the connection and try again.',1);b.disabled=false};"
  "x.open('POST','/update?js=1');x.send(new FormData(f))}})()</script>";

// The scan runs only when asked; names are set as text, never as HTML.
static const char SCAN_JS[] PROGMEM =
  "<script>(function(){var b=document.getElementById('scan'),l=document.getElementById('nets'),n=0;"
  "function say(t){l.textContent='';var p=document.createElement('p');p.className='hint';p.textContent=t;l.appendChild(p);b.disabled=false}"
  "function ask(){var x=new XMLHttpRequest();x.open('GET','/scan?'+Date.now());x.timeout=8000;"
  "x.onload=function(){var d;try{d=JSON.parse(x.responseText)}catch(e){return say('Sign in again, then scan.')}"
  "if(d.scanning){if(++n<20)setTimeout(ask,1500);else say('No result. Try again.');return}if(d.error)return say(d.error);"
  "d.networks.sort(function(a,b){return b.rssi-a.rssi});say(d.networks.length?'Tap one to use its name. 2.4 GHz only; hidden networks are not listed.':'No networks heard.');"
  "d.networks.forEach(function(w){var k=document.createElement('button');k.type='button';k.className='alt';"
  "k.textContent=w.ssid+' ('+w.rssi+' dBm)';k.onclick=function(){document.getElementById('ssid').value=w.ssid};l.appendChild(k)})};"
  "x.onerror=x.ontimeout=function(){if(++n<20)setTimeout(ask,1500);else say('No answer. Try again.')};x.send()}"
  "b.onclick=function(){n=0;say('Scanning...');b.disabled=true;ask()}})()</script>";

enum Kind : uint8_t { SETUP, SIGN_IN, FULL };

static void head(String &o) {
  const String title = esc(appTitle());
  o = F("<!DOCTYPE html><html lang=en><head><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<link rel=icon href='data:,'><title>");
  o += title;
  o += F(" - " APP_NAME "</title><style>");
  o += FPSTR(STYLE);
  o += F("</style></head><body><h1>");
  o += title;
  o += F("</h1>");
  if (s_note.length()) {
    o += s_noteBad ? F("<p class='note bad'>") : F("<p class=note>");
    o += esc(s_note); o += F("</p>");
    s_note = "";
  }
}

static void status(String &o) {
  o = F("<section><h2>Status</h2><table>");
  o += row("Firmware", esc(FW_VERSION));
  o += row("Running for", upText(millis() / 1000));
  o += row("Memory", "free " + kb(webui::memFree()) + ", lowest " + kb(webui::memLowest()) + ", biggest block " + kb(webui::memBlock()));
  String w = net::modeName();
  if (WiFi.status() == WL_CONNECTED)
    w = "\"" + esc(net::activeSsid()) + "\", " + String(WiFi.RSSI()) + " dBm, " + WiFi.BSSIDstr() + " ch " + String(WiFi.channel());
  if (net::mode() == net::Mode::Hotspot) w += ", hotspot " + esc(net::hotspotSsid()) + " up";
  o += row("Wi-Fi", w);
  o += row("Address", net::ip().toString() + ", " + esc(net::hostname()) + ".local");
  appRows(o);
  o += F("</table></section>");
}

static void logSection(String &o) {
  o = F("<section><h2>Log</h2><pre>");
  char line[100]; uint32_t at;
  for (int k = 0; devlog::line(k, line, sizeof line, at); k++) {
    const unsigned long s = at / 1000;
    char t[16];
    if (s < 3600) snprintf(t, sizeof t, "%4lus ", s);
    else snprintf(t, sizeof t, "%3luh%02lum ", s / 3600, s / 60 % 60);
    o += t; o += esc(line); o += '\n';
  }
  o += F("</pre></section>");
}

static void nameSection(String &o) {
  const String fixed = webui::appHostnameFixed();
  if (fixed.length()) return;            // the project sets it, in a section of its own if at all
  o = F("<section><h2>Name</h2><form method=post action=/name><input name=name maxlength=32 required pattern='[A-Za-z0-9\\-]+' value='");
  o += esc(net::hostname());
  o += F("'><button>Save</button></form><p class=hint>The address is this name with .local after it. Letters, numbers and dashes.</p></section>");
}

static void wifiSection(String &o) {
  o = F("<section><h2>Wi-Fi</h2><form method=post action=/wifi><input id=ssid name=ssid maxlength=32 required placeholder='Network name' value='");
  o += esc(net::savedSsid());
  o += F("'><input type=password name=pass maxlength=63 placeholder='Password (blank keeps the saved one)'>"
         "<label class=show><input type=checkbox name=open value=1> Open network, no password</label>"
         "<button>Save and join</button><button type=button class=alt id=scan>Scan</button></form><div id=nets></div>");
  o += FPSTR(SCAN_JS);
  if (strlen(WEBUI_DEFAULT_SSID)) {
    o += F("<form method=post action=/wifi><input type=hidden name=builtin value=1><button class=alt>Use the built-in network (");
    o += esc(WEBUI_DEFAULT_SSID);
    o += F(")</button></form>");
  }
  o += F("<p class=hint>Joining another network ends this visit; open the page again on that network.</p></section>");
}

// Piece i of the page. app: the project's next section, -1 once they're all out.
static bool piece(int i, String &o, Kind kind, int &app) {
  if (i == 0) { head(o); return true; }
  if (kind != FULL) {
    if (i > 1) return false;
    if (kind == SETUP) {
      o = F("<section><h2>Set the admin password</h2><form method=post action=/setup>"
            "<input type=password name=pw minlength=8 required autocomplete=new-password placeholder='8 characters or more'>"
            "<input type=password name=pw2 required autocomplete=new-password placeholder='The same again'>"
            "<button>Save</button></form></section>");
    } else {
      o = F("<section><h2>Sign in</h2><form method=post action=/login>"
            "<input type=password name=pw required autocomplete=current-password placeholder='Admin password'>"
            "<button>Sign in</button></form><p class=hint>" WEBUI_RECOVERY_TEXT "</p></section>");
    }
    o += FPSTR(PAGE_END);
    return true;
  }
  if (i == 1) { status(o); return true; }
  if (app >= 0) {
    if (appSection(app, o)) { app++; return true; }
    app = -1; o = "";
  }
  switch (app--) {                           // -1, -2, ... : the rest of the shared sections
    case -1: if (devlog::on()) logSection(o); return true;
    case -2:
      o = F("<section><h2>Firmware update</h2><form id=fw method=post action=/update enctype=multipart/form-data>"
            "<input type=file name=fw accept=.bin required><button>Install</button></form><p id=fwm class=note hidden></p>"
            "<p class=hint>The device restarts with it. Settings are kept.</p></section>");
      o += FPSTR(UPLOAD_JS);
      return true;
    case -3: nameSection(o); return true;
    case -4: wifiSection(o); return true;
    case -5:
      o = F("<section><h2>This device</h2><form method=post action=/restart style='display:inline'><button class=alt>Restart</button></form>"
            "<form method=post action=/logout style='display:inline'><button class=alt>Sign out</button></form>"
            "<p class=hint>This page turns itself off when it hasn't been used for a while. It comes back after a start-up "
            "and while the setup hotspot is open.</p></section>");
      o += FPSTR(PAGE_END);
      return true;
  }
  return false;
}

static void sendPage(AsyncWebServerRequest *r) {
  const Kind kind = !auth::adminSet() ? SETUP : isAdmin(r) ? FULL : SIGN_IN;
  int app = 0;
  webui::sendPieces(r, "text/html", [kind, app](int i, String &o) mutable { return piece(i, o, kind, app); });
}

// ---- routes -----------------------------------------------------------------------

// A redirect to the page that auth may add its cookie to.
static AsyncWebServerResponse *toPage(AsyncWebServerRequest *r) {
  AsyncWebServerResponse *res = r->beginResponse(302, "text/plain", "");
  res->addHeader("Location", "/");
  res->addHeader("Cache-Control", "no-store");
  return res;
}

static void addRoutes() {
  AsyncWebServer &sv = *s_srv;
  sv.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { sendPage(r); });
  // The upload's script asks this until the device answers again after its restart.
  sv.on("/up", HTTP_GET, [](AsyncWebServerRequest *r) { r->send(200, "text/plain", FW_VERSION); });

  sv.on("/setup", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (auth::adminSet()) { done(r); return; }
    if (webui::formArg(r, "pw") != webui::formArg(r, "pw2")) { note("The two passwords differ.", true); done(r); return; }
    AsyncWebServerResponse *res = toPage(r);
    const String e = auth::setupAdmin(webui::formArg(r, "pw"), res);
    if (e.length()) { delete res; note(e, true); done(r); return; }
    r->send(res);
  });
  sv.on("/login", HTTP_POST, [](AsyncWebServerRequest *r) {
    auth::Role role = auth::Role::None;
    AsyncWebServerResponse *res = toPage(r);
    const String e = auth::login("", webui::formArg(r, "pw"), res, role);
    if (e.length()) { delete res; note(e, true); done(r); return; }
    r->send(res);
  });
  sv.on("/logout", HTTP_POST, [](AsyncWebServerRequest *r) {
    AsyncWebServerResponse *res = toPage(r);
    auth::logout(r, res);
    r->send(res);
  });

  // Everything below needs the admin.
  sv.on("/name", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!isAdmin(r)) { done(r); return; }
    String n = webui::formArg(r, "name"); n.trim();
    const String fixed = webui::appHostnameFixed();
    if (fixed.length()) note(fixed, true);
    else if (net::setHostname(n)) note("Name saved. The address is now " + n + ".local.");
    else note("Use 1-32 letters, numbers or dashes (not at the start or end).", true);
    done(r);
  });
  sv.on("/scan", HTTP_GET, [](AsyncWebServerRequest *r) {          // {"scanning":true} until it's done
    if (!isAdmin(r)) { r->send(403, "text/plain", "Sign in"); return; }
    r->send(200, "application/json", net::scanJson());
  });
  sv.on("/wifi", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!isAdmin(r)) { done(r); return; }
    if (strlen(WEBUI_DEFAULT_SSID) && webui::formArg(r, "builtin") == "1") {
      net::requestForget();
      note("Back to the built-in network: joining \"" WEBUI_DEFAULT_SSID "\".");
      done(r); return;
    }
    String ssid = webui::formArg(r, "ssid"); ssid.trim();
    const String pass = webui::formArg(r, "pass");
    const bool open = webui::formArg(r, "open") == "1";
    if (ssid.length() < 1 || ssid.length() > 32) note("Network name must be 1-32 characters.", true);
    else if (pass.length() && (pass.length() < 8 || pass.length() > 63)) note("Wi-Fi passwords are 8-63 characters.", true);
    else if (open && pass.length()) note("Not saved: a password was typed and \"Open network\" was ticked. Use one or the other.", true);
    else if (open && ssid == net::savedSsid() && net::savedPass().length())
      note("Not saved: a blank password keeps the saved one for the same network.", true);
    else if (!open && !pass.length() && ssid != net::savedSsid())
      note("Not saved: \"" + ssid + "\" is another network, so it needs its own password.", true);
    else { net::requestConnect(ssid, pass); note("Saved. Joining \"" + ssid + "\"..."); }
    done(r);
  });
  sv.on("/restart", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (!isAdmin(r)) { done(r); return; }
    note("Restarting: open this page again in a moment.");
    done(r);
    restarts::because("Restart button");
    ota::scheduleRestart(1500);
  });
  // Firmware upload: the body comes in chunks via the upload callback; the request callback
  // runs once at the end with the verdict.
  sv.on("/update", HTTP_POST,
    [](AsyncWebServerRequest *r) {
      const bool js = r->hasParam("js");           // the page's script: a plain answer, no redirect
      if (!isAdmin(r)) { if (js) r->send(403, "text/plain", "Sign in first."); else done(r); return; }
      if (!s_upErr.length() && !s_upDone) s_upErr = "No firmware file received.";
      if (s_upErr.length()) {
        if (js) r->send(400, "text/plain", s_upErr);
        else { note(s_upErr, true); done(r); }
        s_upErr = "";
        return;
      }
      s_upDone = false;
      if (js) r->send(200, "text/plain", "ok");
      else { note("Firmware received. Restarting with it: open this page again in a moment."); done(r); }
      restarts::because("Update");
      ota::scheduleRestart();
    },
    [](AsyncWebServerRequest *r, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
      s_lastVisit = s_lastAny = millis() | 1;      // a slow upload isn't an idle page
      if (!isAdmin(r)) return;                     // never touches another browser's upload
      if (index == 0) { s_upDone = false; s_upErr = ota::uploadStart(filename, r->contentLength()); }
      if (s_upErr.length()) return;                // ignore the rest of a refused file
      if (len) s_upErr = ota::uploadChunk(data, len, index);
      if (s_upErr.isEmpty() && final) { s_upErr = ota::uploadFinish(); s_upDone = s_upErr.isEmpty(); }
      if (s_upErr.length()) ota::uploadAbort();
    });
  appRoutes(sv);
  // Setup hotspot: phones' "is there internet?" checks and typed addresses go to the page.
  sv.onNotFound([](AsyncWebServerRequest *r) {
    if (net::mode() == net::Mode::Hotspot) webui::redirect(r, "http://" + net::ip().toString() + "/");
    else r->send(404, "text/plain", "Not found");
  });
}

// ---- on and off ---------------------------------------------------------------------

static void start(const char *why) {
  s_srv = new AsyncWebServer(80);
  s_srv->addMiddleware(&s_headers);
  s_srv->addMiddleware([](AsyncWebServerRequest *, ArMiddlewareNext next) { s_lastVisit = s_lastAny = millis() | 1; next(); });
  addRoutes();
  s_srv->begin();
  devlog::add("web", ("page on (" + String(why) + "): http://" + net::hostname() + ".local/").c_str());
  appPage(true);
}

static void stop() {
  delete s_srv;                       // the routes too: their memory is back
  s_srv = nullptr;
  devlog::add("web", "page off (not needed now)");
  appPage(false);
}

void ask(bool want) {
  if (want) { s_askedAt = millis() | 1; return; }        // loop() starts it
  s_askedAt = 0; s_lastVisit = 0; s_startOver = true;
}

void begin() {
  for (const char *h : { "Host", "Cookie", "Content-Type", "Content-Length", WEBUI_KEEP_HEADERS }) s_headers.keep(h);
  s_begun = true;
}

void loop() {
  static uint32_t at = 0;
  const uint32_t now = millis();
  if (!s_begun || now - at < 500) return;
  at = now;
  if (now >= WEBUI_PAGE_START_MS) s_startOver = true;
  if (s_askedAt && now - s_askedAt >= WEBUI_PAGE_IDLE_MS) s_askedAt = 0;
  if (s_lastVisit && now - s_lastVisit >= WEBUI_PAGE_IDLE_MS) s_lastVisit = 0;
  const char *why = nullptr;
  if (!auth::adminSet()) why = "no admin password yet";
  else if (net::mode() == net::Mode::Hotspot) why = "setup hotspot open";
  else if (!s_startOver) why = "start-up";
  else if (s_askedAt) why = "asked for";
  else if (s_lastVisit) why = "visited";
  else why = appWanted();
  if (why && !s_srv) start(why);
  // Not while an answer may still be going out: the server mustn't go from under it.
  else if (!why && s_srv && now - s_lastAny > 15000) stop();
}

}  // namespace plain
