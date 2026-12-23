// esp-webui-core — web sign-in
// SPDX-License-Identifier: GPL-3.0-or-later
#include "devlog.h"
#include "auth.h"
#include "webui_config.h"
#include "webui.h"
#include "accounts.h"
#include "net.h"
#include <ESPAsyncWebServer.h>
#include "platform.h"
#if WEBUI_ESP8266
#include <ESP8266WiFi.h>
#include <bearssl/bearssl.h>
#else
#include <SHA2Builder.h>
#include <PBKDF2_HMACBuilder.h>
#endif
#include <time.h>


namespace auth {

static constexpr const char *COOKIE        = APP_COOKIE;
#if WEBUI_ESP8266
static constexpr int      MAX_SESSIONS     = 8;    // the ESP8266 has little RAM
#else
static constexpr int      MAX_SESSIONS     = 48;   // ~20 phones + admin devices
#endif
static constexpr uint32_t SESSION_DAYS     = 30;
static constexpr uint32_t RESET_HOLD_MS    = 10000;   // hold to clear passwords
static constexpr uint32_t FACTORY_HOLD_MS  = 30000;   // keep holding: erase everything
#if WEBUI_ESP8266
static constexpr int      PBKDF2_ITER      = 400;   // 2000 would hold the 80 MHz chip's watchdog too long
#else
static constexpr int      PBKDF2_ITER      = 2000;
#endif
static constexpr int      MAX_FAILS        = 5;
static constexpr uint32_t LOCKOUT_MS       = 30000;
static constexpr int      PER_USER_MAX     = 4;    // one account's devices; more replaces its own oldest
static constexpr uint32_t APPROVAL_WAIT_MS = 20000;   // approve on the device within this
static constexpr uint32_t PICKUP_WAIT_MS   = 30000;   // then the browser collects its cookie

struct Session {
  char     tok[33];      // empty = free slot
  uint8_t  role;
  uint8_t  user;         // account slot (Role::User)
  uint16_t gen;          // the account's generation when they signed in
  uint32_t lastSeen;     // unix time, 0 = clock not set yet
};

static Preferences prefs;
static webui::Mutex mtx;
static Session  s_sess[MAX_SESSIONS];
static uint32_t s_usedMs[MAX_SESSIONS];   // millis() of last use (not saved): picks which to replace
static bool     s_sessDirty = false;
static String   s_adminHash;
// Wrong-password counters: one per account, the last for admin / unknown names,
// so one person's typos never lock out everyone else.
static int      s_fails[users::MAX + 2];        // musicians, then admin, then unknown names
static uint32_t s_lockUntil[users::MAX + 2];

static volatile int s_buttonStage = 0;

// Sign-in by approval (WEBUI_APPROVAL): one request at a time.
static struct {
  char     id[33];
  char     tok[33];      // the new session, waiting to be picked up
  uint8_t  state;        // 0 none, 1 waiting for approval, 2 approved (cookie waiting)
  uint32_t startMs;
} s_appr;

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  devlog::add("auth", buf);
}

const char *roleName(Role r) {
  return r == Role::Admin ? "admin" : r == Role::User ? "user" : "none";
}

// ---- helpers --------------------------------------------------------------

static void randomHex(char *out, size_t bytes) {   // out needs 2*bytes+1
  static const char *hx = "0123456789abcdef";
  for (size_t i = 0; i < bytes; i++) {
    uint8_t b = webuiRandom() & 0xff;
    out[2 * i] = hx[b >> 4]; out[2 * i + 1] = hx[b & 15];
  }
  out[2 * bytes] = 0;
}

static bool sameText(const char *a, const char *b) {   // constant time for equal lengths
  size_t la = strlen(a), lb = strlen(b);
  uint8_t d = la != lb;
  for (size_t i = 0; i < la && i < lb; i++) d |= a[i] ^ b[i];
  return d == 0;
}

static uint32_t nowUnix() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)t : 0;   // 0 until NTP has set the clock
}

// Stored as "<salt hex>$<hash hex>"
#if WEBUI_ESP8266
// PBKDF2-HMAC-SHA256, one 32-byte block, by hand on BearSSL (the ESP32 core has a class for it).
static String hashPassword(const String &pw, const String &saltHex) {
  br_hmac_key_context kc;
  br_hmac_key_init(&kc, &br_sha256_vtable, pw.c_str(), pw.length());
  br_hmac_context hc;
  uint8_t u[32], t[32];
  const uint8_t one[4] = {0, 0, 0, 1};
  br_hmac_init(&hc, &kc, 0);
  br_hmac_update(&hc, saltHex.c_str(), saltHex.length());
  br_hmac_update(&hc, one, 4);
  br_hmac_out(&hc, u);
  memcpy(t, u, 32);
  for (int i = 1; i < PBKDF2_ITER; i++) {
    br_hmac_init(&hc, &kc, 0);
    br_hmac_update(&hc, u, 32);
    br_hmac_out(&hc, u);
    for (int k = 0; k < 32; k++) t[k] ^= u[k];
    if ((i & 63) == 0) ESP.wdtFeed();
  }
  static const char *hx = "0123456789abcdef";
  String out = saltHex + "$";
  for (int k = 0; k < 32; k++) { out += hx[t[k] >> 4]; out += hx[t[k] & 15]; }
  return out;
}
#else
static String hashPassword(const String &pw, const String &saltHex) {
  SHA256Builder sha;
  PBKDF2_HMACBuilder kdf(&sha, pw, saltHex, PBKDF2_ITER);
  kdf.begin();
  kdf.calculate();
  return saltHex + "$" + kdf.toString();
}
#endif
static String newHash(const String &pw) {
  char salt[33]; randomHex(salt, 16);
  uint32_t t0 = millis();
  String h = hashPassword(pw, salt);
  logf("password hashed in %lu ms", millis() - t0);
  return h;
}
static bool checkPassword(const String &pw, const String &stored) {
  int d = stored.indexOf('$');
  if (pw.isEmpty() || d <= 0) return false;
  return sameText(hashPassword(pw, stored.substring(0, d)).c_str(), stored.c_str());
}
String makeHash(const String &pw) { return newHash(pw); }
bool hashMatches(const String &pw, const String &stored) { return checkPassword(pw, stored); }

static String cookieToken(AsyncWebServerRequest *r) {
  if (!r->hasHeader("Cookie")) return String();
  String c = r->getHeader("Cookie")->value();
  String key = String(COOKIE) + "=";
  int i = c.indexOf(key);
  while (i > 0 && c[i - 1] != ' ' && c[i - 1] != ';') i = c.indexOf(key, i + 1);
  if (i < 0) return String();
  int e = c.indexOf(';', i);
  return c.substring(i + key.length(), e < 0 ? c.length() : e);
}

static String cookieFor(const char *tok) {
  return String(COOKIE) + "=" + tok + "; Max-Age=" + String(SESSION_DAYS * 86400UL) +
         "; Path=/; HttpOnly; SameSite=Strict";
}
static void setCookie(AsyncWebServerResponse *res, const char *tok) {
  res->addHeader("Set-Cookie", cookieFor(tok));
}

// ---- sessions (call with mtx held) -----------------------------------------

static void saveSessions() {
  prefs.putBytes("sess", s_sess, sizeof(s_sess));
  s_sessDirty = false;
}

// Which session to replace when one is needed: a is "older" than b.
static bool older(int a, int b) {
  if (s_sess[a].lastSeen != s_sess[b].lastSeen) return s_sess[a].lastSeen < s_sess[b].lastSeen;
  return s_usedMs[a] < s_usedMs[b];
}

static const char *newSession(Role role, int user = 0, uint16_t gen = 0) {
  int slot = -1;
  // An account already signed in on PER_USER_MAX devices replaces their own oldest,
  // so one device signing in over and over can't push everyone else out.
  if (role == Role::User) {
    int mine = 0, oldestMine = -1;
    for (int i = 0; i < MAX_SESSIONS; i++)
      if (s_sess[i].tok[0] && s_sess[i].role == (uint8_t)Role::User && s_sess[i].user == user) {
        mine++;
        if (oldestMine < 0 || older(i, oldestMine)) oldestMine = i;
      }
    if (mine >= PER_USER_MAX) slot = oldestMine;
  }
  if (slot < 0)
    for (int i = 0; i < MAX_SESSIONS; i++) if (!s_sess[i].tok[0]) { slot = i; break; }
  if (slot < 0) {   // all in use: replace the least recently used, accounts before admins
    for (int pass = 0; pass < 2 && slot < 0; pass++)
      for (int i = 0; i < MAX_SESSIONS; i++) {
        if (pass == 0 && s_sess[i].role == (uint8_t)Role::Admin) continue;
        if (slot < 0 || older(i, slot)) slot = i;
      }
  }
  randomHex(s_sess[slot].tok, 16);
  s_sess[slot].role = (uint8_t)role;
  s_sess[slot].user = user;
  s_sess[slot].gen = gen;
  s_sess[slot].lastSeen = nowUnix();
  s_usedMs[slot] = millis();
  saveSessions();
  if (role == Role::User) logf("account %d signed in (session %d)", user, slot);
  else logf("%s signed in (session %d)", roleName(role), slot);
  return s_sess[slot].tok;
}

static void clearSessions() {
  memset(s_sess, 0, sizeof(s_sess));
  saveSessions();
}

// ---- public ---------------------------------------------------------------

bool hasButton() { return BUTTON_PIN >= 0; }

void begin() {
  if (BUTTON_PIN >= 0) pinMode(BUTTON_PIN, INPUT_PULLUP);
  prefs.begin("auth", false);
  s_adminHash = prefs.getString("admin", "");
  if (prefs.getBytes("sess", s_sess, sizeof(s_sess)) != sizeof(s_sess)) memset(s_sess, 0, sizeof(s_sess));
  for (auto &s : s_sess) s.tok[32] = 0;
  {   // the clock, for session expiry. configTime() also resets the time zone to UTC:
      // put back whatever zone the project set before this.
    const char *tz = getenv("TZ");
    const String keep = tz ? tz : "";
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    if (keep.length()) { setenv("TZ", keep.c_str(), 1); tzset(); }
  }
  logf("%s; %d signed-in device(s)",
       s_adminHash.length() ? "admin password set" : "FIRST RUN: no admin password yet", sessionCount());
}

void loop() {
  const uint32_t ms = millis();

  // Recovery button. Acts on release, so holding on to the next stage never
  // does the earlier one first:
  //   release 10-30 s  clear the admin password, sign everyone out, automatic IP addresses
  //   held 30 s        erase every setting (factory reset), right away
  static bool     wasDown = false;
  static uint32_t downAt = 0;
  bool down = BUTTON_PIN >= 0 && digitalRead(BUTTON_PIN) == LOW;
  if (down && !wasDown) {
    downAt = ms;
    logf("BOOT button pressed");
  }
  const uint32_t held = ms - downAt;
  if (down && held >= RESET_HOLD_MS && s_buttonStage != 2)
    logf("held 10 s: let go now to clear passwords, or keep holding to 30 s to erase ALL settings");
  if (down && held >= FACTORY_HOLD_MS) {
    logf("BOOT button held 30 s: factory reset");
    webui::factoryReset();               // does not return
  }
  s_buttonStage = !down ? 0 : held >= RESET_HOLD_MS ? 2 : 1;
  if (!down && wasDown && held >= RESET_HOLD_MS) {
    clearPasswords("with the BOOT button");
    net::clearFixedIps();                // a wrong fixed address can't lock anyone out either
  }
  if (WEBUI_APPROVAL && !down && wasDown && held > 30 && held < 1500) approve("with the " WEBUI_BUTTON_NAME " button");
  wasDown = down;

  webui::Lock lk(mtx);

  // Approval requests time out. Signed difference, read under the lock: a request
  // started on another task a moment ago must not look ~49 days old.
  const int32_t age = (int32_t)(millis() - s_appr.startMs);
  if (s_appr.state == 1 && age > (int32_t)APPROVAL_WAIT_MS) { s_appr.state = 0; logf("approval request expired"); }
  if (s_appr.state == 2 && age > (int32_t)PICKUP_WAIT_MS)  s_appr.state = 0;

  // Expire unused sessions and save last-seen dates (at most daily per session).
  static uint32_t lastHousekeep = 0;
  if (ms - lastHousekeep > 60000) {
    lastHousekeep = ms;
    uint32_t now = nowUnix();
    for (auto &s : s_sess) {
      if (s.tok[0] && now && s.lastSeen && now - s.lastSeen > SESSION_DAYS * 86400UL) {
        logf("session expired (unused %lu days)", SESSION_DAYS);
        memset(&s, 0, sizeof(s)); s_sessDirty = true;
      }
    }
    if (s_sessDirty) saveSessions();
  }
}

bool adminSet()            { webui::Lock lk(mtx); return s_adminHash.length(); }

void clearPasswords(const char *where) {
  webui::Lock lk(mtx);
  prefs.remove("admin");
  s_adminHash = "";
  clearSessions();
  s_appr.state = 0;
  logf("admin password cleared %s, everyone signed out. Open the web page to set a new one.", where);
}

int  buttonStage()         { return s_buttonStage; }

int sessionCount() {
  webui::Lock lk(mtx);
  int n = 0;
  for (auto &s : s_sess) if (s.tok[0]) n++;
  return n;
}

Who whoIs(AsyncWebServerRequest *r) {
  Who w{Role::None, -1, 0};
  String tok = cookieToken(r);
  if (tok.length() != 32) return w;
  {
    webui::Lock lk(mtx);
    for (int i = 0; i < MAX_SESSIONS; i++) {
      Session &s = s_sess[i];
      if (s.tok[0] && sameText(s.tok, tok.c_str())) {
        s_usedMs[i] = millis();
        uint32_t now = nowUnix();
        if (now && now - s.lastSeen > 86400) { s.lastSeen = now; s_sessDirty = true; }
        w.role = (Role)s.role;
        if (w.role == Role::User) { w.user = s.user; w.gen = s.gen; }
        break;
      }
    }
  }
  if (w.role == Role::User && !users::valid(w.user, w.gen)) w = Who{Role::None, -1, 0};   // reset, turned off or deleted
  return w;
}

Role roleOf(AsyncWebServerRequest *r) { return whoIs(r).role; }

void signOutUser(int user) {
  webui::Lock lk(mtx);
  bool any = false;
  for (auto &s : s_sess)
    if (s.tok[0] && s.role == (uint8_t)Role::User && s.user == user) { memset(&s, 0, sizeof(s)); any = true; }
  if (any) { saveSessions(); logf("account %d signed out everywhere", user); }
}

static String checkNewPassword(const String &pw, size_t minLen, const char *who) {
  if (pw.length() < minLen) return String(who) + " password must be at least " + String(minLen) + " characters.";
  if (pw.length() > 64) return String(who) + " password must be 64 characters or fewer.";
  return String();
}

String setupAdmin(const String &pw, AsyncWebServerResponse *res) {
  String e = checkNewPassword(pw, 8, "Admin");
  if (e.length()) return e;
  String h = newHash(pw);
  webui::Lock lk(mtx);
  if (s_adminHash.length()) return "An admin password is already set. Sign in instead.";
  s_adminHash = h;
  prefs.putString("admin", h);
  logf("admin password created");
  setCookie(res, newSession(Role::Admin));
  return String();
}

String login(const String &nameIn, const String &pw, AsyncWebServerResponse *res, Role &roleOut) {
  String name = nameIn; name.trim();
  const bool asAdmin = name.isEmpty() || name.equalsIgnoreCase("admin");
  const int slot = asAdmin ? -1 : users::find(name);
  // which wrong-password counter: a musician's own, admin's own, or one for unknown
  // names (so mistyped names never pause the admin's sign-in)
  const int k = slot >= 0 ? slot : asAdmin ? users::MAX : users::MAX + 1;
  String admin;
  {
    webui::Lock lk(mtx);
    if (s_lockUntil[k] && (int32_t)(millis() - s_lockUntil[k]) < 0)
      return "Too many wrong passwords. Wait " + String((s_lockUntil[k] - millis()) / 1000 + 1) + " s and try again.";
    admin = s_adminHash;
  }
  Role role = Role::None;
  String err = "Wrong password.";
  int user = -1;
  if (asAdmin) {
    if (admin.length() && checkPassword(pw, admin)) role = Role::Admin;
#if WEBUI_SIGNIN_BY_PASSWORD
    else if (name.isEmpty() && admin.length()) {   // not the admin's: whose is it?
      err = users::checkByPassword(pw, user);
      if (err.isEmpty()) role = Role::User;
    }
#endif
  } else {
    err = users::check(name, pw, user);
    if (err.isEmpty()) role = Role::User;
  }

  webui::Lock lk(mtx);
  if (role == Role::None) {
    if (++s_fails[k] >= MAX_FAILS) {
      s_fails[k] = 0;
      s_lockUntil[k] = millis() + LOCKOUT_MS;
      logf("%d wrong passwords for %s: sign-in paused for %lu s", MAX_FAILS, asAdmin ? "admin" : name.c_str(), LOCKOUT_MS / 1000);
    }
    return err;
  }
  s_fails[k] = 0; s_lockUntil[k] = 0;
  roleOut = role;
  setCookie(res, role == Role::User ? newSession(role, user, users::generation(user)) : newSession(role));
  return String();
}

String approvalStart(String &idOut) {
  if (!WEBUI_APPROVAL) return "Sign-in by approval isn't available on this device.";
  webui::Lock lk(mtx);
  if (!s_adminHash.length()) return "Set up the admin password first.";
  randomHex(s_appr.id, 16);          // a newer request replaces an older one
  s_appr.startMs = millis();
  s_appr.state = 1;
  idOut = s_appr.id;
  logf("approval requested: approve it on the device within %lu s", APPROVAL_WAIT_MS / 1000);
  return String();
}

String approvalPoll(const String &id, String &cookieOut) {
  webui::Lock lk(mtx);
  if (s_appr.state == 0 || id.length() != 32 || !sameText(s_appr.id, id.c_str())) return "expired";
  if (s_appr.state == 1) return "pending";
  cookieOut = cookieFor(s_appr.tok);  // one-time pickup
  s_appr.state = 0;
  return "approved";
}

bool approvalPending() { webui::Lock lk(mtx); return s_appr.state == 1; }

bool approve(const char *where) {
  webui::Lock lk(mtx);
  if (s_appr.state != 1) return false;
  const int user = WEBUI_APPROVAL_ACCOUNT;
  strcpy(s_appr.tok, newSession(Role::User, user, users::generation(user)));
  s_appr.state = 2;
  s_appr.startMs = millis();
  logf("sign-in approved %s", where);
  return true;
}

void logout(AsyncWebServerRequest *r, AsyncWebServerResponse *res) {
  String tok = cookieToken(r);
  webui::Lock lk(mtx);
  for (auto &s : s_sess) {
    if (s.tok[0] && sameText(s.tok, tok.c_str())) { memset(&s, 0, sizeof(s)); saveSessions(); logf("signed out"); }
  }
  res->addHeader("Set-Cookie", String(COOKIE) + "=; Max-Age=0; Path=/; HttpOnly; SameSite=Strict");
}

void signOutAll() {
  webui::Lock lk(mtx);
  clearSessions();
  s_appr.state = 0;
  logf("all devices signed out");
}

String changeAdminPassword(const String &current, const String &next) {
  String stored;
  { webui::Lock lk(mtx); stored = s_adminHash; }
  if (!checkPassword(current, stored)) return "Current admin password is wrong.";
  String e = checkNewPassword(next, 8, "Admin");
  if (e.length()) return e;
  String h = newHash(next);
  webui::Lock lk(mtx);
  s_adminHash = h;
  prefs.putString("admin", h);
  logf("admin password changed");
  return String();
}

String adminHash()    { webui::Lock lk(mtx); return s_adminHash; }

bool validHash(const String &h) {
  int d = h.indexOf('$');
  if (d != 32 || h.length() != 32 + 1 + 64) return false;
  for (size_t i = 0; i < h.length(); i++) if (i != 32 && !isxdigit((unsigned char)h[i])) return false;
  return true;
}

String importAdminHash(const String &admin) {
  if (!validHash(admin)) return "The backup's admin password entry is damaged.";
  webui::Lock lk(mtx);
  s_adminHash = admin; prefs.putString("admin", admin);
  logf("admin password restored from a backup");
  return String();
}

String setupFromBackup(const String &admin, AsyncWebServerResponse *res) {
  {
    webui::Lock lk(mtx);
    if (s_adminHash.length()) return "An admin password is already set. Sign in instead.";
  }
  String e = importAdminHash(admin);
  if (e.length()) return e;
  webui::Lock lk(mtx);
  setCookie(res, newSession(Role::Admin));
  return String();
}

}  // namespace auth
