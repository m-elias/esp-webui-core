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

// Request headers the page keeps besides its own (the rest go as soon as a request arrives,
// ~1 KB each): a project's own, as "Name", "Name",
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

// The project's own Preferences namespaces, erased by a factory reset along with the
// library's ("net", "auth"). E.g. #define WEBUI_APP_NAMESPACES "sys", "mixer"
#ifndef WEBUI_APP_NAMESPACES
#define WEBUI_APP_NAMESPACES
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

// Sign-in by password alone (optional): no name list on the sign-in page. The admin
// password signs in as admin; otherwise the project's users::checkByPassword() finds
// the account (so every account, and the admin, needs a different password).
// Without other accounts the page is already password-only.
#ifndef WEBUI_SIGNIN_BY_PASSWORD
#define WEBUI_SIGNIN_BY_PASSWORD 0
#endif

// Sign-in by approval at the device (optional). The sign-in page gets a "No password?"
// card; the browser waits up to 20 s while the project approves it with auth::approve()
// (e.g. a key press on the device; the recovery button's short press does it too).
// The approved browser is signed in to account WEBUI_APPROVAL_ACCOUNT (accounts.h),
// which the project's users::valid() must accept.
#ifndef WEBUI_APPROVAL
#define WEBUI_APPROVAL 0
#endif

#ifndef WEBUI_APPROVAL_ACCOUNT
#define WEBUI_APPROVAL_ACCOUNT 0
#endif

// The plain page (plain.h): how long it stays on after start-up, and after the last visit.
#ifndef WEBUI_PAGE_START_MS
#define WEBUI_PAGE_START_MS (10UL * 60 * 1000)
#endif
#ifndef WEBUI_PAGE_IDLE_MS
#define WEBUI_PAGE_IDLE_MS (30UL * 60 * 1000)
#endif
