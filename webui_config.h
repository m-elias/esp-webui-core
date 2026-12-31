// esp-webui-core — what the library needs from the project, with defaults.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The project keeps two headers beside its .ino (the library sits in the sketch's
// src/webui folder and finds them there):
//   app_config.h  APP_NAME, APP_BANNER, APP_HOSTNAME, APP_HOTSPOT_PREFIX,
//                 APP_FW_MARKER, APP_COOKIE, WEBUI_TABS, and the optional WEBUI_* below
//   board.h       BOARD_NAME, BUTTON_PIN (-1 = none), and ETH_PHY_* for wired Ethernet
// See README.md for each setting.
#pragma once
#include <Arduino.h>
#include "app_config.h"
#include "board.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

#ifndef BUTTON_PIN
#define BUTTON_PIN -1               // no recovery button
#endif

// Wired Ethernet when board.h gives the PHY (e.g. LAN8720 or IP101 boards); otherwise Wi-Fi only.
#if defined(ETH_PHY_TYPE_)
#define WEBUI_ETH 1
#else
#define WEBUI_ETH 0
#endif

// Device log on the Update page: how many lines (0 = off, e.g. a project with its own log page).
#ifndef WEBUI_LOG_LINES
#define WEBUI_LOG_LINES 40
#endif

// Low memory: below either limit a request is answered 503 "busy" before any of its
// response is built (webui.js tries a read again shortly). Bytes of the internal heap.
#ifndef WEBUI_LOW_FREE
#define WEBUI_LOW_FREE 16384        // free memory
#endif
#ifndef WEBUI_LOW_BLOCK
#define WEBUI_LOW_BLOCK 6144        // biggest free block (a send buffer needs one piece)
#endif

// Wi-Fi buffers on boards without PSRAM: Arduino lets Wi-Fi take up to 32 receive and
// 32 send buffers (~1.6 KB each, ~100 KB in all) from free memory in a burst of traffic,
// e.g. a page load: on the plain ESP32 that emptied memory to a few KB. Capped at this
// many each (0 = Arduino's own numbers). Needs the build to wrap esp_wifi_init: linker
// flag -Wl,--wrap=esp_wifi_init and -DWEBUI_WRAP_WIFI_INIT (see README); without them
// nothing changes. Boards with PSRAM keep Arduino's numbers.
#ifndef WEBUI_WIFI_BUFS
#define WEBUI_WIFI_BUFS 12
#endif

#ifndef WEBUI_ACCENT
#define WEBUI_ACCENT "#4a8fcc"      // default accent colour (Settings > Appearance)
#endif

// The project's own Preferences namespaces, erased by a factory reset along with the
// library's ("net", "auth", "ui"). E.g. #define WEBUI_APP_NAMESPACES "sys", "mixer"
#ifndef WEBUI_APP_NAMESPACES
#define WEBUI_APP_NAMESPACES
#endif

// Home screens: 1 = pages link the home-screen icon and app manifest ("Add to Home
// screen" makes an app-like shortcut); 0 = tab icon only.
#ifndef WEBUI_HOMESCREEN
#define WEBUI_HOMESCREEN 1
#endif
// The name under the home-screen icon (keep it short: phones cut it at ~12 letters).
#ifndef WEBUI_SHORT_NAME
#define WEBUI_SHORT_NAME APP_NAME
#endif

// Extra <head> markup on every page (e.g. an app stylesheet).
#ifndef WEBUI_HEAD_EXTRA
#define WEBUI_HEAD_EXTRA ""
#endif

// Browser-tab names for pages that aren't tabs, as JS object entries:
// e.g. #define WEBUI_EXTRA_TITLES "'/card':'Sign-in card'"
#ifndef WEBUI_EXTRA_TITLES
#define WEBUI_EXTRA_TITLES ""
#endif

// Backup & restore: what the backup holds, in one sentence (Update page).
#ifndef WEBUI_BACKUP_WHAT
#define WEBUI_BACKUP_WHAT "One file with this device's settings."
#endif

// The project's own cards on the Update page (HTML, with a <script> if they need one),
// shown between the previous version and the backup. The page's $() and msg() are there;
// run code from window's load event.
#ifndef WEBUI_UPDATE_CARDS
#define WEBUI_UPDATE_CARDS ""
#endif

// Runs right after a backup file is read, before any check, as JS with `b` = the backup.
// It may change b, e.g. to accept a sister project's backups:
//   "if(b.app==='Other Device'){ b.app='This Device'; delete b.secrets; }"
#ifndef WEBUI_RESTORE_PREP_JS
#define WEBUI_RESTORE_PREP_JS ""
#endif

// The project's part of a restore, as JS: an async function body run with
// (b, post, note) after the library has checked the file. Throw a message to stop.
#ifndef WEBUI_RESTORE_APP_JS
#define WEBUI_RESTORE_APP_JS ""
#endif

// The recovery button's name on the board (board.h), e.g. "BOOT".
#ifndef WEBUI_BUTTON_NAME
#define WEBUI_BUTTON_NAME "recovery"
#endif

// The forgotten-password note.
#ifndef WEBUI_RECOVERY_TEXT
#if BUTTON_PIN >= 0
#define WEBUI_RECOVERY_TEXT "Forgot the admin password? Hold the board's <b>" WEBUI_BUTTON_NAME "</b> button for 10 seconds " \
  "and let go: the password is cleared and everyone is signed out (network and settings stay). " \
  "Holding it 30 seconds erases every setting."
#else
#define WEBUI_RECOVERY_TEXT "Forgot the admin password? Re-flash the device and restore a backup."
#endif
#endif

// The tab bar: [path, label, short label (phones)] for each tab, as a JS array.
#ifndef WEBUI_TABS
#define WEBUI_TABS "[['/','Status','Status'],['/settings','Settings','Settings'],['/network','Network','Net'],['/update','Update','Update']]"
#endif

// Sign-in page with other accounts: the admin's entry in the name list, and the
// hint for a forgotten account password.
#ifndef WEBUI_ADMIN_LABEL
#define WEBUI_ADMIN_LABEL "Admin"
#endif
#ifndef WEBUI_ACCOUNT_FORGOT
#define WEBUI_ACCOUNT_FORGOT "Forgot your password? Ask the admin to reset it."
#endif

// Sign-in by password alone (optional): no name list on the sign-in page. The admin
// password signs in as admin; otherwise the project's users::checkByPassword() finds
// the account (so every account, and the admin, needs a different password).
// Without other accounts the page is already password-only.
#ifndef WEBUI_SIGNIN_BY_PASSWORD
#define WEBUI_SIGNIN_BY_PASSWORD 0
#endif
#ifndef WEBUI_SIGNIN_HINT            // under the password field
#if WEBUI_SIGNIN_BY_PASSWORD
#define WEBUI_SIGNIN_HINT "Your password signs you in to your account."
#else
#define WEBUI_SIGNIN_HINT "Admin password."
#endif
#endif

// Sign-in by approval at the device (optional). The sign-in page gets a "No password?"
// card; the browser waits up to 20 s while the project approves it with auth::approve()
// (e.g. a key press on the device; the recovery button's short press does it too).
// The approved browser is signed in to account WEBUI_APPROVAL_ACCOUNT (accounts.h),
// which the project's users::valid() must accept.
#ifndef WEBUI_APPROVAL
#define WEBUI_APPROVAL 0
#endif

// The other accounts' bar has a "Password" link to change their own password
// (0: a shared account whose password the admin sets, e.g. the DMX Deck's operator).
#ifndef WEBUI_USER_PASSWORD
#define WEBUI_USER_PASSWORD 1
#endif
#ifndef WEBUI_APPROVAL_ACCOUNT
#define WEBUI_APPROVAL_ACCOUNT 0
#endif
#ifndef WEBUI_APPROVAL_TEXT          // what to do, on the sign-in page
#define WEBUI_APPROVAL_TEXT "Press this, then approve it on the device within 20 seconds."
#endif
#ifndef WEBUI_APPROVAL_WAITING       // the button while waiting ("… 15 s" is added)
#define WEBUI_APPROVAL_WAITING "Waiting for approval on the device\u2026"
#endif

// Backup file format version: raise it when the project's part changes so older
// firmware refuses a newer file.
#ifndef WEBUI_BACKUP_FORMAT
#define WEBUI_BACKUP_FORMAT "1"
#endif

#ifndef CAPTIVE_DIAG
#define CAPTIVE_DIAG 0              // 1 = log every HTTP request while the hotspot is up
#endif
