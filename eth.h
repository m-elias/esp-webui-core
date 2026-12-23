// esp-webui-core — wired Ethernet (LAN8720)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <IPAddress.h>

namespace eth {

void begin(const char *hostname);   // starts the PHY; DHCP runs on its own
bool started();                     // the PHY answered at start-up
bool linkUp();                      // cable plugged into a live port
bool hasIp();                       // link up and an address from DHCP
IPAddress ip();
int  speedMbps();                   // 10 / 100, 0 when no link
bool fullDuplex();
String mac();
void setHostname(const char *name);
void config(uint32_t ip, uint32_t gw, uint32_t mask, uint32_t dns);   // fixed address; ip 0 = automatic (DHCP)
IPAddress gateway();
IPAddress subnet();
IPAddress dns();
void *netif();                      // esp_netif_t* (for ARP checks), nullptr without Ethernet

}  // namespace eth
