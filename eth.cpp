// esp-webui-core — wired Ethernet (an RMII PHY set in board.h: LAN8720, IP101, ...)
// SPDX-License-Identifier: GPL-3.0-or-later
#if !defined(ESP8266)
#include <soc/soc_caps.h>
#endif
#include "devlog.h"
#include "eth.h"
#include "webui_config.h"

#if WEBUI_ETH
#include <ETH.h>
#include <Network.h>
#include <esp_mac.h>

namespace eth {

static bool s_started = false;
static volatile bool s_link = false, s_ip = false;

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  devlog::add("eth", buf);
}

static void onEvent(arduino_event_id_t ev, arduino_event_info_t) {
  switch (ev) {
    case ARDUINO_EVENT_ETH_CONNECTED:
      s_link = true;
      logf("link up, %u Mbps %s duplex", ETH.linkSpeed(), ETH.fullDuplex() ? "full" : "half");
      break;
    case ARDUINO_EVENT_ETH_GOT_IP:
      s_ip = true;
      logf("got IP %s", ETH.localIP().toString().c_str());
      break;
    case ARDUINO_EVENT_ETH_LOST_IP:
      s_ip = false;
      logf("lost IP");
      break;
    case ARDUINO_EVENT_ETH_DISCONNECTED:
      s_link = false; s_ip = false;
      logf("link down (cable unplugged?)");
      break;
    case ARDUINO_EVENT_ETH_STOP:
      s_link = false; s_ip = false;
      break;
    default: break;
  }
}

void begin(const char *hostname) {
  // Ethernet uses the Wi-Fi station's MAC address. The two are never up at
  // the same time (net.cpp turns the station off while Ethernet has an
  // address), and with one MAC the router hands out the same IP on either,
  // so <name>.local and bookmarks keep working after a switch.
  // Not on chips without their own Wi-Fi (ESP32-P4): Ethernet keeps the chip's own address there.
#if SOC_WIFI_SUPPORTED
  uint8_t mac[6];
  if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) esp_iface_mac_addr_set(mac, ESP_MAC_ETH);
#endif
  Network.onEvent(onEvent);
  ETH.setHostname(hostname);
  s_started = ETH.begin(ETH_PHY_TYPE_, ETH_PHY_ADDR_, ETH_PHY_MDC_, ETH_PHY_MDIO_, ETH_PHY_POWER_, ETH_CLK_MODE_);
  if (s_started) logf("started (" BOARD_NAME "), MAC %s", ETH.macAddress().c_str());
  else logf("ERROR: the Ethernet chip did not answer (wrong board build?)");
}

bool started()     { return s_started; }
bool linkUp()      { return s_link; }
bool hasIp()       { return s_link && s_ip; }
IPAddress ip()     { return hasIp() ? ETH.localIP() : IPAddress(); }
int speedMbps()    { return s_link ? ETH.linkSpeed() : 0; }
bool fullDuplex()  { return s_link && ETH.fullDuplex(); }
String mac()       { return s_started ? ETH.macAddress() : String(); }
void setHostname(const char *name) { if (s_started) ETH.setHostname(name); }
void config(uint32_t ip, uint32_t gw, uint32_t mask, uint32_t dns) {
  if (!s_started) return;
  if (ip) { ETH.config(IPAddress(ip), IPAddress(gw), IPAddress(mask), IPAddress(dns)); logf("fixed address %s", IPAddress(ip).toString().c_str()); }
  else ETH.config(IPAddress((uint32_t)0), IPAddress((uint32_t)0), IPAddress((uint32_t)0));
}
IPAddress gateway() { return hasIp() ? ETH.gatewayIP() : IPAddress(); }
IPAddress subnet()  { return hasIp() ? ETH.subnetMask() : IPAddress(); }
IPAddress dns()     { return hasIp() ? ETH.dnsIP() : IPAddress(); }
void *netif()       { return s_started ? (void *)ETH.netif() : nullptr; }

}  // namespace eth

#else   // no Ethernet on this board: always "none", so net.cpp goes straight to Wi-Fi

namespace eth {
void begin(const char *) {}
bool started()     { return false; }
bool linkUp()      { return false; }
bool hasIp()       { return false; }
IPAddress ip()     { return IPAddress(); }
int speedMbps()    { return 0; }
bool fullDuplex()  { return false; }
String mac()       { return String(); }
void setHostname(const char *) {}
void config(uint32_t, uint32_t, uint32_t, uint32_t) {}
IPAddress gateway() { return IPAddress(); }
IPAddress subnet()  { return IPAddress(); }
IPAddress dns()     { return IPAddress(); }
void *netif()       { return nullptr; }
}  // namespace eth

#endif
