// esp-webui-core — network manager: Ethernet first, Wi-Fi station as
// fallback, setup hotspot when neither works
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#if __has_include("../../app_config.h")
#include "../../app_config.h"
#else
#include "app_config.h"
#endif
#include <Arduino.h>
#include <IPAddress.h>

namespace net {

enum class Mode : uint8_t {
  Connecting,   // waiting for Ethernet, or trying the saved Wi-Fi network
  Ethernet,     // wired network up (Wi-Fi station off)
  Connected,    // joined the saved Wi-Fi network
  Hotspot       // fallback access point up (still retrying Ethernet / the saved network)
};

constexpr const char *DEFAULT_HOSTNAME = APP_HOSTNAME;

void begin();
void loop();

Mode mode();
const char *modeName();
String hostname();
String savedSsid();
String savedPass();       // for backups only
String backupSsid();      // backup network ("" = none)
String backupPass();      // for backups only
String activeSsid();      // the network joined right now ("" = none)
bool onBackup();          // joined to the backup network
String hotspotSsid();
IPAddress ip();          // Ethernet IP, else Wi-Fi station IP, else hotspot IP
bool wifiLinked();       // Wi-Fi station joined (not used while Ethernet is up)
int rssi();              // station signal, 0 if not connected
int hotspotClosesIn();   // seconds until the hotspot closes after joining, -1 if not counting down

// Requests from the web UI. They are applied in loop(), not in the web
// server's task, so the HTTP reply can go out before Wi-Fi changes.
void requestConnect(const String &ssid, const String &pass);  // empty pass + same SSID keeps the saved pass
void requestForget();                                         // the backup, if any, becomes the main network
void requestBackup(const String &ssid, const String &pass);    // empty pass + same SSID keeps the saved pass
void requestForgetBackup();
bool setHostname(const String &name);  // validates; returns false if invalid. Saved and applied
                                       // (mDNS too) in loop(); called before begin(), from the start

// Fixed IP address, kept per Wi-Fi network (by name) and for Ethernet. A network
// without one gets its address from the router. If the gateway doesn't answer
// from a fixed address, the device uses an automatic one until it restarts or the
// setting is saved again (ipWarning() says so). gw "" = none: only its own network is
// reachable (no internet, no clock from NTP) and there's no gateway check.
String ipJson();                        // {"main":{..},"backup":{..},"eth":{..},"cur":{..},"warn":".."}
String ipBackupJson();                  // [{"ssid":..,"ip":..,"gw":..,"mask":..,"dns":..},{"eth":1,..}]
// Save one: target is a saved network's name, or eth. ip "" = automatic. check: when
// that connection is in use, refuse an address something else answers on.
// Returns "" or a plain-language error.
// now: take effect at once if that connection is in use (rejoining); else at its next join.
String setFixedIp(const String &ssid, bool eth, const String &ip, const String &gw,
                  const String &mask, const String &dns, bool check, bool now = true);
void clearFixedIps();                   // every connection back to automatic
String ipWarning();

// Scan helper for the UI: returns JSON {"scanning":true} or {"networks":[...]}
String scanJson();

String jsonEscape(const String &s);

}  // namespace net
