// esp-webui-core — web sign-in
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Roles:
//   Admin — password always required. Every page.
//   User  — another account (accounts.h; e.g. the soundboard's musicians): only
//           what the project allows them.
//   None  — sign-in page only.
//
// Sessions are random tokens in a cookie, kept across restarts, and expire
// after 30 days unused (once the clock is set from the internet).
//
// Recovery button (board.h BUTTON_PIN; -1 = none):
//   hold 10-30 s and let go  clear the admin password, sign everyone out
//   hold 30 s                erase every setting (factory reset)
// A pin already low at start-up is ignored until it has been high once.
#pragma once
#include <Arduino.h>

class AsyncWebServerRequest;
class AsyncWebServerResponse;

namespace auth {

enum class Role : uint8_t { None = 0, User = 1, Admin = 2 };
const char *roleName(Role r);

void begin();
void loop();                       // recovery button, saving sign-ins

bool adminSet();                   // false until first-run setup is done

// Who sent this request (from its session cookie). An account whose sign-in
// was reset, turned off or deleted since counts as None.
struct Who { Role role; int user; uint16_t gen; };
Who  whoIs(AsyncWebServerRequest *r);
Role roleOf(AsyncWebServerRequest *r);
void signOutUser(int user);        // every device of one account

// Each returns "" on success or a message for the user. On success the
// response gets the session cookie.
String setupAdmin(const String &pw, AsyncWebServerResponse *res);
// name "" or "admin" = the admin password; otherwise an account (accounts.h).
String login(const String &name, const String &pw, AsyncWebServerResponse *res, Role &roleOut);

// Forgot the admin password: clear it and sign everyone out (network and
// other settings stay). Physical access only (recovery button).
void   clearPasswords(const char *where);
// Recovery button hold: 0 not held, 1 held (<10 s), 2 held 10-30 s.
int    buttonStage();
bool   hasButton();

// Sign-in by approval at the device (WEBUI_APPROVAL): start returns a request id
// (secret, kept by the browser); poll reports "pending", "approved" or "expired"; on
// "approved", cookieOut is the Set-Cookie value to send back (picked up once).
// A newer request replaces an older one.
String approvalStart(String &idOut);
String approvalPoll(const String &id, String &cookieOut);
bool   approvalPending();          // e.g. to flash a key or LED
// Approve the waiting request (where = for the log). False if nothing was waiting.
bool   approve(const char *where);
void logout(AsyncWebServerRequest *r, AsyncWebServerResponse *res);
void signOutAll();                 // every device, including this one
int  sessionCount();

String changeAdminPassword(const String &current, const String &next);

// Backup / restore: the stored password hash ("salt$hash", never the
// password itself). Import returns "" or an error.
String adminHash();
bool   validHash(const String &h);
// Password hashing, shared with the other accounts.
String makeHash(const String &pw);
bool   hashMatches(const String &pw, const String &stored);
String importAdminHash(const String &admin);
// First run only (no admin password yet): take the password from a backup
// and sign this browser in as admin, so the rest of the restore can follow.
String setupFromBackup(const String &admin, AsyncWebServerResponse *res);

}  // namespace auth
