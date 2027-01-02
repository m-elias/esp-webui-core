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
// The project's headers sit beside its .ino; this folder is src/webui, so they are two
// levels up. (The ESP8266 build doesn't put the sketch folder on the include path.)
#if __has_include("../../app_config.h")
#include "../../app_config.h"
#include "../../board.h"
#else
#include "app_config.h"
#include "board.h"
#endif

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

// 1 = the default device name ends in the last 4 digits of the MAC, like the hotspot's name
// (fan-controller-3b02.local), for projects with several of the same device on one network.
// Only until a name is saved.
#ifndef WEBUI_HOSTNAME_MAC
#define WEBUI_HOSTNAME_MAC 0
#endif

// Device log on the Update page: how many lines (0 = off, e.g. a project with its own log page).
#ifndef WEBUI_LOG_LINES
#if defined(ESP8266)
#define WEBUI_LOG_LINES 12          // the ESP8266 has ~40 KB of RAM for everything
#else
#define WEBUI_LOG_LINES 40
#endif
#endif

// Low memory: below either limit a request is answered 503 "busy" before any of its
// response is built (webui.js tries a read again shortly). Bytes of the internal heap.
#ifndef WEBUI_LOW_FREE
#if defined(ESP8266)
#define WEBUI_LOW_FREE 9000         // free memory
#else
#define WEBUI_LOW_FREE 16384
#endif
#endif
#ifndef WEBUI_LOW_BLOCK
#if defined(ESP8266)
#define WEBUI_LOW_BLOCK 3000        // biggest free block (a send buffer needs one piece)
#else
#define WEBUI_LOW_BLOCK 6144
#endif
#endif

// Answers (pages, styles, scripts, icons, JSON) take turns: at most WEBUI_MAX_SENDING go out
// at once and the rest wait their turn (up to WEBUI_TURN_WAIT_MS, then "busy"), instead of all
// holding send buffers together. Two browsers loading pages ask for ~16 files at once, which the
// ESP8266's ~40 KB can't hold. 0 = off (every answer goes out straight away).
#ifndef WEBUI_MAX_SENDING
#if defined(ESP8266)
#define WEBUI_MAX_SENDING 2
#else
#define WEBUI_MAX_SENDING 0
#endif
#endif
#ifndef WEBUI_TURN_QUEUE
#define WEBUI_TURN_QUEUE 12         // answers that may wait for a turn; more than that get "busy"
#endif
#ifndef WEBUI_TURN_WAIT_MS
#define WEBUI_TURN_WAIT_MS 8000
#endif

// Drop the request headers the library doesn't read as soon as a request arrives (each keeps
// ~1 KB of them until answered). WEBUI_KEEP_HEADERS: the project's own, as "Name", "Name",
#ifndef WEBUI_TRIM_HEADERS
#if defined(ESP8266)
#define WEBUI_TRIM_HEADERS 1
#else
#define WEBUI_TRIM_HEADERS 0
#endif
#endif
#ifndef WEBUI_KEEP_HEADERS
#define WEBUI_KEEP_HEADERS
#endif

// Setup hotspot with a saved Wi-Fi network: opens once Wi-Fi has been missing this long (not
// joined since start-up, or lost), and the network is tried again every 30 s until then.
// 30 s by default; a hands-off device may wait minutes so a router restart opens no hotspots.
#ifndef WEBUI_HOTSPOT_AFTER_MS
#define WEBUI_HOTSPOT_AFTER_MS 30000
#endif
// The same wait when the network hasn't been joined yet: since start-up, or since another one was
// saved (someone is probably waiting for it).
#ifndef WEBUI_HOTSPOT_JOIN_MS
#define WEBUI_HOTSPOT_JOIN_MS WEBUI_HOTSPOT_AFTER_MS
#endif
// The hotspot's WPA2 password ("" = an open network). A project can make one per device
// with the appHotspotPassword() hook (webui.h) instead. 8 characters at least, else open.
#ifndef WEBUI_HOTSPOT_PASS
#define WEBUI_HOTSPOT_PASS ""
#endif
// A built-in Wi-Fi network, used when none is saved (and again after "forget"). "" = none:
// the setup hotspot opens instead.
#ifndef WEBUI_DEFAULT_SSID
#define WEBUI_DEFAULT_SSID ""
#endif
#ifndef WEBUI_DEFAULT_PASS
#define WEBUI_DEFAULT_PASS ""
#endif

// ESP8266: run the radio as 802.11g (not n) while the setup hotspot is up. Some laptop Wi-Fi
// cards (Intel AX among them) lose most packets on an ESP8266 hotspot in n mode. The radio
// goes back to n at the next join with the hotspot closed.
#ifndef WEBUI_HOTSPOT_11G
#define WEBUI_HOTSPOT_11G 1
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
