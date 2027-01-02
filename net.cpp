// esp-webui-core — network manager: Ethernet first, Wi-Fi station as
// fallback, setup hotspot when neither works
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Behaviour:
//  - Ethernet comes first. At start-up the device waits ETH_WAIT_MS for a
//    wired address before touching Wi-Fi. While Ethernet has an address the
//    Wi-Fi station stays off (two interfaces on one LAN confuse routing) and
//    any setup hotspot closes (at once if empty, else after HOTSPOT_CLOSE_MS).
//  - Cable plugged in while Wi-Fi uses a fixed address, on a chip whose Ethernet and
//    Wi-Fi have different MAC addresses (ESP32-P4): Wi-Fi steps aside for ETH_WAIT_MS.
//    If the router offers Ethernet that same address, the DHCP client would find it "in
//    use" (by our own Wi-Fi), refuse it, and never get on Ethernet.
//  - Ethernet down (no cable, no DHCP): the Wi-Fi rules below apply. No saved
//    network: the setup hotspot starts after NO_NET_HOTSPOT_MS.
//  - Saved network (or the built-in WEBUI_DEFAULT_SSID)? Join it. Not joined
//    within 30 s -> start a hotspot (AP+STA) so a phone can reach the setup page;
//    with WEBUI_HOTSPOT_AFTER_MS longer, keep retrying every 30 s until Wi-Fi has
//    been missing that long.
//  - Lost the network for 30 s while connected -> hotspot again (same wait).
//  - In hotspot mode the saved network is retried every 60 s, but only while
//    nobody is connected to the hotspot (retrying can move the radio channel
//    and drop hotspot clients).
//  - Once the saved network is joined, the hotspot shuts down right away if
//    it's empty, or after HOTSPOT_CLOSE_MS if a phone is still on it (phones
//    often stay on a no-internet network until it disappears).
//  - A DNS server answers every name with the hotspot IP, so phones show the
//    setup page automatically (captive portal).
//  - Backup network (optional): if the main network can't be joined within
//    30 s, or is lost for 30 s, the backup is tried before the hotspot. While
//    on the backup, the device looks for the main network every 2 minutes and
//    goes back to it once it's in range.
//  - Fixed IP address (optional), per Wi-Fi network (by name) and for Ethernet.
//    Before one is saved for the connection in use, the device asks the network
//    (ARP) whether anything already answers on it and refuses if so. After
//    connecting with a fixed address it checks the gateway answers; if it
//    doesn't within 8 s, the device uses an automatic address until it restarts
//    or the setting is saved again, and the Network page says so. The gateway can be
//    left blank (own network only, no internet): then there's no such check.
//  - Strongest access point: when several APs share the network name, join
//    the strongest. While connected, if the signal is below "Good", scan
//    every minute and move to an AP that is clearly stronger (roaming; the
//    ESP32 doesn't do this on its own).

#if !defined(ESP8266)
#include <soc/soc_caps.h>
#endif
#include "devlog.h"
#include "net.h"
#include "webui_config.h"
#include "platform.h"
#include "webui.h"          // appHotspotPassword()
#include "eth.h"
#include "captive_dns.h"
#include "hotspot_dhcp_esp8266.h"
#if WEBUI_ESP8266
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <lwip/netif.h>
#include <lwip/etharp.h>
#else
#include <WiFi.h>
#include <ESPmDNS.h>
#include <esp_mac.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <lwip/etharp.h>
#endif

// Wi-Fi buffers (WEBUI_WIFI_BUFS): Arduino calls esp_wifi_init() with up to 32 dynamic
// receive and send buffers; the build wraps that call (-Wl,--wrap=esp_wifi_init) so the
// numbers can be lowered first on boards without PSRAM. A burst then waits for a buffer
// (or a packet is dropped and sent again) instead of emptying memory.
#if defined(WEBUI_WRAP_WIFI_INIT) && WEBUI_WIFI_BUFS > 0
extern "C" esp_err_t __real_esp_wifi_init(const wifi_init_config_t *config);
extern "C" esp_err_t __wrap_esp_wifi_init(const wifi_init_config_t *config) {
  if (!config || psramFound()) return __real_esp_wifi_init(config);
  wifi_init_config_t c = *config;
  const int n = WEBUI_WIFI_BUFS;
  if (c.dynamic_rx_buf_num == 0 || c.dynamic_rx_buf_num > n) c.dynamic_rx_buf_num = n;
  if (c.tx_buf_type == 1 && c.dynamic_tx_buf_num > n) c.dynamic_tx_buf_num = n;
  if (c.rx_ba_win >= c.dynamic_rx_buf_num) c.rx_ba_win = c.dynamic_rx_buf_num / 2;   // must be smaller
  const esp_err_t e = __real_esp_wifi_init(&c);
  char b[72];
  snprintf(b, sizeof b, "buffers: %d receive, %d send at most (no PSRAM)", (int)c.dynamic_rx_buf_num,
           (int)(c.tx_buf_type == 1 ? c.dynamic_tx_buf_num : c.static_tx_buf_num));
  devlog::add("wifi", b);
  return e;
}
#endif

namespace net {

#if WEBUI_ESP8266
#define WEBUI_AUTH_OPEN ENC_TYPE_NONE
#else
#define WEBUI_AUTH_OPEN WIFI_AUTH_OPEN
#endif
static constexpr uint32_t CONNECT_TIMEOUT_MS  = 30000;
static constexpr uint32_t LOST_TIMEOUT_MS     = 30000;
static constexpr uint32_t HOTSPOT_RETRY_MS    = 60000;
static constexpr uint32_t HOTSPOT_CLOSE_MS    = 60000;
static constexpr uint32_t LOST_REJOIN_MS      = 10000;   // lost this long: rejoin, picking the strongest AP
static constexpr uint32_t ROAM_FIRST_MS       = 15000;   // first roaming check after connecting
static constexpr uint32_t ROAM_EVERY_MS       = 60000;   // then this often, while the signal is weak
static constexpr int      ROAM_BELOW_DBM      = -67;     // only look for a better AP below this
static constexpr int      ROAM_GAIN_DB        = 10;      // move only if the other AP is this much stronger
static constexpr uint32_t MAIN_CHECK_MS       = 120000;  // on the backup: look for the main network this often
static constexpr int      MAIN_BACK_DBM       = -75;     // go back to the main network at this signal or better
static constexpr uint32_t ETH_WAIT_MS         = 6000;    // at start-up: time for Ethernet DHCP before Wi-Fi
static constexpr uint32_t NO_NET_HOTSPOT_MS   = 10000;   // no Ethernet, no saved Wi-Fi: hotspot after this
static const IPAddress    HOTSPOT_IP(192, 168, 4, 1);

static Preferences prefs;
static Mode        s_mode = Mode::Connecting;
static String      s_ssid, s_pass, s_host;      // main network, device name
static String      s_ssid2, s_pass2;            // backup network ("" = none)
static uint8_t     s_active = 0;                // network being used or joined: 0 main, 1 backup
static bool        s_triedOther = false;        // this join attempt already moved to the other network
static uint32_t    s_nextMainCheck = 0;         // on the backup: next look for the main network
static uint32_t    s_stateSince = 0;     // when the current mode started
static uint32_t    s_lostSince  = 0;     // when a connected link dropped (0 = not lost)
static uint32_t    s_lastRetry  = 0;
static bool        s_hotspotUp  = false;
static bool        s_mdnsUp     = false;
static uint32_t    s_closeAt    = 0;     // hotspot close deadline after joining (0 = none)
static bool        s_rejoined   = false; // already rejoined during this outage
static uint32_t    s_outSince   = 0;     // Wi-Fi missing since (0 = joined): the hotspot waits hotspotWait()
static bool        s_joined     = false; // the saved network has been joined, since start-up or since it was saved
static bool        s_waitNoted  = false; // said once per outage that the hotspot waits
static uint32_t    s_nextRoam   = 0;     // next roaming check (millis)
static volatile bool s_roamScan = false; // a roaming scan is running (not a web-page scan)
static bool        s_wifiStarted = false;// the station (or hotspot) has been started since boot

// pending requests from the web task
static volatile bool s_pendingConnect = false, s_pendingForget = false, s_pendingHost = false;
static volatile bool s_pendingBackup = false, s_pendingForgetBackup = false;
static String        s_newSsid, s_newPass, s_newHost, s_newSsid2, s_newPass2;
// The request*() and setHostname() calls come from the web server's task, the loop
// reads them: s_reqMtx keeps a String from being read while it is being written.
static webui::Mutex  s_reqMtx;
static volatile bool s_wantScan = false;          // a page asked for a scan: started by the loop
static volatile bool s_scanRefused = false;       // ... and the radio said no

// Fixed addresses: two Wi-Fi networks (the main and the backup, by name) and Ethernet.
// Addresses are as IPAddress casts them (network byte order); ip 0 = automatic.
struct Fixed { char ssid[33]; uint32_t ip, gw, mask, dns; };
static Fixed       s_fw[2], s_fe;
static bool        s_offWifi = false, s_offEth = false;   // gateway didn't answer: automatic until restart / save
static Fixed       s_ethSet = {};               // what Ethernet was last set to (all 0 = automatic)
static bool        s_staFixed = false;          // the station was last set to a fixed address
static String      s_ipWarn;
static volatile bool s_pendingIp = false;       // a fixed address changed: apply it
static volatile bool s_pendingRejoin = false;   // ... and rejoin Wi-Fi with it
static struct { bool on, eth; uint32_t gw, next; uint8_t tries; } s_gwc = {};   // gateway check
static constexpr uint8_t GW_TRIES = 8;          // one ARP request a second

static bool hasBackup() { return s_ssid.length() && s_ssid2.length(); }
static const String &curSsid() { return s_active && s_ssid2.length() ? s_ssid2 : s_ssid; }
static const String &curPass() { return s_active && s_ssid2.length() ? s_pass2 : s_pass; }

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  devlog::add("wifi", buf);
}

static void startMdns() {
  if (s_mdnsUp) MDNS.end();
  s_mdnsUp = MDNS.begin(s_host.c_str());
  if (s_mdnsUp) {
    MDNS.addService("http", "tcp", 80);
    logf("mDNS: http://%s.local", s_host.c_str());
  } else {
    logf("mDNS failed to start");
  }
}

// ESP8266: 802.11g while the setup hotspot is up (WEBUI_HOTSPOT_11G), n otherwise. The mode
// is the radio's, so it covers the station too: it goes back to n at the next join with the
// hotspot closed (changing it while joined would drop the link).
#if WEBUI_ESP8266
static void radioMode(bool g) {
  const WiFiPhyMode_t want = g ? WIFI_PHY_MODE_11G : WIFI_PHY_MODE_11N;
  if (WiFi.getPhyMode() == want) return;
  WiFi.setPhyMode(want);
  logf(g ? "radio: 802.11g for the hotspot (some laptops lose packets in n)" : "radio: 802.11n");
}
#endif

static void startHotspot() {
  s_wifiStarted = true;
  if (s_hotspotUp) {                     // still up (e.g. was closing when Ethernet dropped)
    s_closeAt = 0;
    if (s_mode != Mode::Hotspot) { s_mode = Mode::Hotspot; s_stateSince = s_lastRetry = millis(); }
    return;
  }
  WiFi.mode(s_ssid.length() ? WIFI_AP_STA : WIFI_AP);
  // Hand out our own IP as the DNS server. Without the last argument the
  // core offers no DNS at all, so phones can't look up their "is there
  // internet?" check address and never show the sign-in pop-up.
#if WEBUI_ESP8266
  WiFi.softAPConfig(HOTSPOT_IP, HOTSPOT_IP, IPAddress(255, 255, 255, 0));
#else
  WiFi.softAPConfig(HOTSPOT_IP, HOTSPOT_IP, IPAddress(255, 255, 255, 0),
                    IPAddress((uint32_t)0), HOTSPOT_IP);
#endif
  const String apName = hotspotSsid();
#if WEBUI_ESP8266
  radioMode(WEBUI_HOTSPOT_11G);
#endif
  // Open network (easy first-time setup). With no saved network we pin it to
  // channel 1; in AP+STA mode the channel follows the saved network's.
  const String apPass = webui::appHotspotPassword();
  const bool locked = apPass.length() >= 8;      // WPA2 needs 8 characters at least
  if (!WiFi.softAP(apName.c_str(), locked ? apPass.c_str() : nullptr, 1)) {
    logf("ERROR: hotspot \"%s\" failed to start", apName.c_str());
  }
  // Most compatible radio settings for older laptop adapters: 20 MHz, b/g/n.
#if !WEBUI_ESP8266
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW20);
  esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
#endif
  // Note: we deliberately do NOT announce a captive-portal URL in DHCP
  // (RFC 8910, WiFi.AP.enableDhcpCaptivePortal()). On Android 17 that made
  // the phone probe http://192.168.4.1/ instead of its usual generate_204
  // check, and it then reported "no internet" with no sign-in prompt.
  captive_dns::start(HOTSPOT_IP);
#if WEBUI_ESP8266
  static WiFiEventHandler onJoin = WiFi.onSoftAPModeStationConnected([](const WiFiEventSoftAPModeStationConnected &e) {
    logf("hotspot: phone joined %02X:%02X:%02X:%02X:%02X:%02X (aid %d)", e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5], (int)e.aid);
  });
  static WiFiEventHandler onLeave = WiFi.onSoftAPModeStationDisconnected([](const WiFiEventSoftAPModeStationDisconnected &e) {
    logf("hotspot: phone left %02X:%02X:%02X:%02X:%02X:%02X", e.mac[0], e.mac[1], e.mac[2], e.mac[3], e.mac[4], e.mac[5]);
  });
  (void)onJoin; (void)onLeave;
  hotspot_dhcp::start();
#endif
  s_hotspotUp = true;
  s_mode = Mode::Hotspot;
  s_stateSince = s_lastRetry = millis();
  startMdns();
  logf("hotspot up: \"%s\" (%s, channel %d) at http://%s/",
       apName.c_str(), locked ? "WPA2" : "open", WiFi.channel(), HOTSPOT_IP.toString().c_str());
}

static void stopHotspot() {
  s_closeAt = 0;
  if (!s_hotspotUp) return;
  captive_dns::stop();
#if WEBUI_ESP8266
  hotspot_dhcp::stop();
#endif
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  s_hotspotUp = false;
  logf("hotspot down");
#if WEBUI_ESP8266
  if (!WiFi.isConnected()) radioMode(false);   // joined: stays as it is until the next join
#endif
}

static const Fixed *fixedFor(const String &ssid) {
  if (ssid.isEmpty()) return nullptr;
  for (const Fixed &f : s_fw) if (f.ip && ssid == f.ssid) return &f;
  return nullptr;
}

// ---- ARP: who answers on an address (works whatever the other device blocks) ----
#if WEBUI_ESP8266
static void arpAsk(bool, uint32_t ip) {
  ip4_addr_t a; a.addr = ip;
  if (netif_default) etharp_request(netif_default, &a);
}
static bool arpHas(bool, uint32_t ip, String *mac = nullptr) {
  ip4_addr_t a; a.addr = ip;
  struct eth_addr *ea = nullptr; const ip4_addr_t *ia = nullptr;
  if (!netif_default || etharp_find_addr(netif_default, &a, &ea, &ia) < 0) return false;
  if (mac && ea) { char b[18]; snprintf(b, sizeof(b), "%02x:%02x:%02x:%02x:%02x:%02x", ea->addr[0], ea->addr[1], ea->addr[2], ea->addr[3], ea->addr[4], ea->addr[5]); *mac = b; }
  return true;
}
#else
struct ArpJob { struct netif *n; ip4_addr_t a; bool ask, found; uint8_t mac[6]; };
static esp_err_t arpRun(void *c) {
  ArpJob *j = (ArpJob *)c;
  if (j->ask) { etharp_request(j->n, &j->a); return ESP_OK; }
  struct eth_addr *ea = nullptr; const ip4_addr_t *ia = nullptr;
  j->found = etharp_find_addr(j->n, &j->a, &ea, &ia) >= 0;
  if (j->found && ea) memcpy(j->mac, ea->addr, 6);
  return ESP_OK;
}
static struct netif *lwipOf(bool ethIf) {
  esp_netif_t *e = ethIf ? (esp_netif_t *)eth::netif() : WiFi.STA.netif();
  return e ? (struct netif *)esp_netif_get_netif_impl(e) : nullptr;
}
static void arpAsk(bool ethIf, uint32_t ip) {
  ArpJob j = {}; j.n = lwipOf(ethIf); j.a.addr = ip; j.ask = true;
  if (j.n) esp_netif_tcpip_exec(arpRun, &j);
}
static bool arpHas(bool ethIf, uint32_t ip, String *mac = nullptr) {
  ArpJob j = {}; j.n = lwipOf(ethIf); j.a.addr = ip;
  if (!j.n || esp_netif_tcpip_exec(arpRun, &j) != ESP_OK || !j.found) return false;
  if (mac) { char b[18]; snprintf(b, sizeof(b), "%02x:%02x:%02x:%02x:%02x:%02x", j.mac[0], j.mac[1], j.mac[2], j.mac[3], j.mac[4], j.mac[5]); *mac = b; }
  return true;
}

#endif

#if WEBUI_ESP8266
static inline void wifiDrop(bool) { WiFi.disconnect(false); }
#else
static inline void wifiDrop(bool erase) { WiFi.disconnect(false, erase); }
#endif

static String ipStr(uint32_t a) { return a ? IPAddress(a).toString() : String(); }

// Before joining: the current network's fixed address, or automatic.
static void applyStaIp() {
  const Fixed *f = s_offWifi ? nullptr : fixedFor(curSsid());
  if (f) {
    WiFi.config(IPAddress(f->ip), IPAddress(f->gw), IPAddress(f->mask), IPAddress(f->dns ? f->dns : f->gw));
    s_staFixed = true;
    logf("fixed address %s on \"%s\"", ipStr(f->ip).c_str(), curSsid().c_str());
  } else if (s_staFixed) {
    WiFi.config(IPAddress((uint32_t)0), IPAddress((uint32_t)0), IPAddress((uint32_t)0));
    s_staFixed = false;
  }
}
static void applyEthIp() {
  Fixed want = {};
  if (s_fe.ip && !s_offEth) { want = s_fe; if (!want.dns) want.dns = want.gw; }
  if (!memcmp(&want, &s_ethSet, sizeof(Fixed))) return;   // unchanged: don't drop the address
  s_ethSet = want;
  eth::config(want.ip, want.gw, want.mask, want.dns);
}
// Just connected: with a fixed address, check the gateway answers.
static void startGatewayCheck(bool ethIf) {
  s_gwc = {};
  const Fixed *f = ethIf ? (s_fe.ip ? &s_fe : nullptr) : (s_staFixed ? fixedFor(curSsid()) : nullptr);
  if (!f || !f->gw || (ethIf ? s_offEth : s_offWifi)) return;   // no gateway set: nothing to ask
  s_gwc.on = true; s_gwc.eth = ethIf; s_gwc.gw = f->gw; s_gwc.next = millis();
}

#if WEBUI_ESP8266
// Why a join fails, once per attempt: refused (password), not heard, or let in but no address.
static bool s_linkUp = false;            // the access point let us in
static int  s_lastReason = -1;           // the last one logged in this attempt
static const char *reasonText(int r) {
  switch (r) {
    case REASON_NO_AP_FOUND:            return "network not heard";
    case REASON_AUTH_FAIL:
    case REASON_4WAY_HANDSHAKE_TIMEOUT:
    case REASON_HANDSHAKE_TIMEOUT:
    case REASON_MIC_FAILURE:            return "refused: is the password right?";
    case REASON_AUTH_EXPIRE:
    case REASON_ASSOC_EXPIRE:
    case REASON_ASSOC_FAIL:             return "the access point didn't answer";
    case REASON_ASSOC_TOOMANY:          return "the access point is full";
    case REASON_BEACON_TIMEOUT:         return "signal lost";
    default:                            return "ended";
  }
}
static void watchStation() {
  static WiFiEventHandler up = WiFi.onStationModeConnected([](const WiFiEventStationModeConnected &e) {
    s_linkUp = true;
    logf("let in by %02X:%02X:%02X:%02X:%02X:%02X ch %d, waiting for an address", e.bssid[0], e.bssid[1], e.bssid[2], e.bssid[3], e.bssid[4], e.bssid[5], e.channel);
  });
  static WiFiEventHandler down = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected &e) {
    s_linkUp = false;
    if ((int)e.reason == s_lastReason || e.reason == REASON_ASSOC_LEAVE) return;    // ASSOC_LEAVE: our own doing
    s_lastReason = e.reason;
    logf("not joined: %s (reason %d)", reasonText(e.reason), (int)e.reason);
  });
  static WiFiEventHandler noIp = WiFi.onStationModeDHCPTimeout([]() { logf("no address from the network's DHCP server"); });
  (void)up; (void)down; (void)noIp;
}
#endif

static void startStation() {
  s_wifiStarted = true;
#if WEBUI_ESP8266
  watchStation();
  s_lastReason = -1;
#endif
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(s_host.c_str());
  if (!s_hotspotUp) WiFi.mode(WIFI_STA);
#if WEBUI_ESP8266
  if (!s_hotspotUp) radioMode(false);
#endif
  wifiDrop(false);
  applyStaIp();
  // Scan every channel and join the strongest access point with this name
  // (the default joins the first one found, which may be a distant one).
#if !WEBUI_ESP8266                      // the ESP8266 SDK already joins the strongest match
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
#endif
  WiFi.begin(curSsid().c_str(), curPass().c_str());
  logf("joining \"%s\"%s", curSsid().c_str(), s_active ? " (backup network)" : "");
}

// Join the main network (or the backup) afresh; a failure there tries the other one.
static void joinFresh(uint8_t which) {
  s_active = which && hasBackup() ? 1 : 0;
  s_triedOther = false;
  startStation();
}

// The name until one is saved: APP_HOSTNAME, with the end of the MAC as in the hotspot's name
// when WEBUI_HOSTNAME_MAC is on.
static String defaultHostname() {
#if WEBUI_HOSTNAME_MAC
  const String ap = hotspotSsid();
  String tail = ap.substring(ap.length() - 4);
  tail.toLowerCase();
  return String(DEFAULT_HOSTNAME) + "-" + tail;
#else
  return DEFAULT_HOSTNAME;
#endif
}

void begin() {
  prefs.begin("net", false);
  s_ssid = prefs.getString("ssid", WEBUI_DEFAULT_SSID);   // none saved: the built-in one, if any
  s_pass = prefs.getString("pass", WEBUI_DEFAULT_PASS);
  s_ssid2 = prefs.getString("ssid2", "");
  s_pass2 = prefs.getString("pass2", "");
  s_host = prefs.getString("host", defaultHostname());
  if (s_pendingHost) {             // named by the project before begin(): use it from the start
    s_pendingHost = false;
    if (s_newHost != s_host) { s_host = s_newHost; prefs.putString("host", s_host); }
  }
  memset(s_fw, 0, sizeof(s_fw)); memset(&s_fe, 0, sizeof(s_fe));
  if (prefs.getBytesLength("ipw0") == sizeof(Fixed)) prefs.getBytes("ipw0", &s_fw[0], sizeof(Fixed));
  if (prefs.getBytesLength("ipw1") == sizeof(Fixed)) prefs.getBytes("ipw1", &s_fw[1], sizeof(Fixed));
  if (prefs.getBytesLength("ipe") == sizeof(Fixed)) prefs.getBytes("ipe", &s_fe, sizeof(Fixed));

  WiFi.persistent(false);          // we keep credentials in our own prefs
  // No Wi-Fi power saving: in modem-sleep the radio only wakes every few
  // beacons, which made the first page load after a pause lag. The device
  // is mains powered, so the extra ~20 mA doesn't matter.
#if WEBUI_ESP8266
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#else
  WiFi.setSleep(false);
#endif
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(s_host.c_str());

  eth::begin(s_host.c_str());
  applyEthIp();
  s_mode = Mode::Connecting;
  s_stateSince = millis();
  if (!eth::started()) {                 // no Ethernet chip: straight to Wi-Fi
    if (s_ssid.isEmpty()) { logf("no saved Wi-Fi network"); startHotspot(); }
    else joinFresh(0);
  } else {
    logf("waiting up to %lus for Ethernet before Wi-Fi", ETH_WAIT_MS / 1000);
  }
}

// Ethernet has an address: Wi-Fi station off, hotspot closing.
static void enterEthernet(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED || s_mode == Mode::Connecting || s_mode == Mode::Connected) {
    WiFi.setAutoReconnect(false);
    wifiDrop(false);
  }
  s_roamScan = false;
  s_mode = Mode::Ethernet; s_stateSince = now; s_lostSince = 0;
  if (s_hotspotUp) {
    if (WiFi.softAPgetStationNum() == 0) stopHotspot();
    else if (!s_closeAt) {
      s_closeAt = now + HOTSPOT_CLOSE_MS;
      logf("Ethernet up; hotspot closes in %lus", HOTSPOT_CLOSE_MS / 1000);
    }
  }
  logf("using Ethernet: http://%s/ (http://%s.local/)", eth::ip().toString().c_str(), s_host.c_str());
  startMdns();
  startGatewayCheck(true);
}

#if !WEBUI_ESP8266 && !SOC_WIFI_SUPPORTED
// Cable in: Wi-Fi off so Ethernet can take an address it also uses (see the top). loop()
// rejoins the same network if Ethernet has no address after ETH_WAIT_MS.
static void stepAside(uint32_t now) {
  logf("Ethernet cable in: Wi-Fi off for up to %lus so Ethernet can get its address", ETH_WAIT_MS / 1000);
  WiFi.setAutoReconnect(false);
  wifiDrop(false);
  s_roamScan = false; s_wifiStarted = false; s_gwc = {};
  s_mode = Mode::Connecting; s_stateSince = now; s_lostSince = 0;
}
#endif

// Ethernet gone: fall back to Wi-Fi (or the hotspot).
static void leaveEthernet(uint32_t now) {
  s_mode = Mode::Connecting; s_stateSince = now;
  if (s_ssid.length()) { logf("Ethernet down: trying Wi-Fi"); joinFresh(0); }
  else logf("Ethernet down and no saved Wi-Fi: setup hotspot in %lus", NO_NET_HOTSPOT_MS / 1000);
}

#if WEBUI_ESP8266
// The core's own scan listens about 0.1 s per channel, which misses networks, more so with a
// phone on the hotspot. This one listens longer (about 4 s in all) and gives its results to WiFi
// as usual (scanComplete(), SSID(i), ...).
struct LongScan : ESP8266WiFiScanClass {
  static bool start() {
    if (_scanStarted) return true;
    const int st = wifi_station_get_connect_status();
    if (st != STATION_GOT_IP && st != STATION_IDLE) wifi_station_disconnect();
    WiFi.scanDelete();
    struct scan_config c;
    memset(&c, 0, sizeof c);
    c.show_hidden = 1;              // the log then tells "hidden" from "not there"
    c.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    c.scan_time.active.min = 150;
    c.scan_time.active.max = 300;
    _scanAsync = true;
    if (!wifi_station_scan(&c, reinterpret_cast<scan_done_cb_t>(&LongScan::_scanDone))) return false;
    _scanComplete = false;
    _scanStarted = true;
    return true;
  }
};
#endif

static void applyPending() {
  if (s_wantScan) {
    s_wantScan = false;
    if (WiFi.scanComplete() == WIFI_SCAN_FAILED) {
      // In hotspot mode the radio may be busy trying the saved network, and it
      // can't scan while joining: stop that attempt (the hotspot stays up; the
      // background retry starts again later).
      if (s_hotspotUp && !WiFi.isConnected()) WiFi.disconnect(false);
      if (!(WiFi.getMode() & WIFI_STA)) WiFi.mode(s_hotspotUp ? WIFI_AP_STA : WIFI_STA);
#if WEBUI_ESP8266
      const bool ok = LongScan::start();
#else
      const bool ok = WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
#endif
      if (!ok) { logf("scan refused by the radio"); s_scanRefused = true; }
    }
  }
  if (s_pendingIp) {
    s_pendingIp = false;
    const bool rejoin = s_pendingRejoin; s_pendingRejoin = false;
    s_offWifi = s_offEth = false; s_ipWarn = ""; s_gwc = {};
    applyEthIp();
    if (s_mode == Mode::Ethernet) startGatewayCheck(true);
    else if (rejoin && s_mode == Mode::Connected) {   // rejoin so the new address takes effect
      startStation();
      s_mode = Mode::Connecting; s_stateSince = millis();
    }
  }
  if (s_pendingHost) {
    s_pendingHost = false;
    { webui::Lock lk(s_reqMtx); s_host = s_newHost; }
    prefs.putString("host", s_host);
    WiFi.setHostname(s_host.c_str());
    eth::setHostname(s_host.c_str());
    startMdns();
  }
  if (s_pendingForget) {
    s_pendingForget = false;
    wifiDrop(true);
    if (s_ssid2.length()) {              // the backup becomes the main network
      logf("main network \"%s\" forgotten; backup \"%s\" is now the main network", s_ssid.c_str(), s_ssid2.c_str());
      s_ssid = s_ssid2; s_pass = s_pass2; s_ssid2 = ""; s_pass2 = "";
      prefs.putString("ssid", s_ssid); prefs.putString("pass", s_pass);
      prefs.remove("ssid2"); prefs.remove("pass2");
      if (s_mode != Mode::Ethernet) { joinFresh(0); if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); } }
    } else {
      prefs.remove("ssid"); prefs.remove("pass");
      s_ssid = WEBUI_DEFAULT_SSID; s_pass = WEBUI_DEFAULT_PASS;
      s_joined = false; s_outSince = 0; s_waitNoted = false;
      if (s_ssid.length()) {              // back to the built-in network
        logf("saved network forgotten; back to the built-in \"%s\"", s_ssid.c_str());
        if (s_mode != Mode::Ethernet) { joinFresh(0); if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); } }
      } else {
        logf("saved network forgotten");
        if (s_mode != Mode::Ethernet) startHotspot();
      }
    }
  }
  if (s_pendingForgetBackup) {
    s_pendingForgetBackup = false;
    prefs.remove("ssid2"); prefs.remove("pass2");
    s_ssid2 = ""; s_pass2 = "";
    logf("backup network forgotten");
    if (s_active && s_mode != Mode::Ethernet) {   // was using it: back to the main network
      joinFresh(0);
      if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); }
    }
    s_active = 0;
  }
  if (s_pendingBackup) {
    s_pendingBackup = false;
    String ns, np;
    { webui::Lock lk(s_reqMtx); ns = s_newSsid2; np = s_newPass2; }
    if (np.isEmpty() && ns == s_ssid2) np = s_pass2;   // keep saved password
    s_ssid2 = ns; s_pass2 = np;
    prefs.putString("ssid2", s_ssid2);
    prefs.putString("pass2", s_pass2);
    logf("backup network \"%s\" saved", s_ssid2.c_str());
    if (s_active && s_mode != Mode::Ethernet) {   // using the backup: rejoin with the new details
      joinFresh(1);
      if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); }
    }
  }
  if (s_pendingConnect) {
    s_pendingConnect = false;
    String ns, np;
    { webui::Lock lk(s_reqMtx); ns = s_newSsid; np = s_newPass; }
    if (np.isEmpty() && ns == s_ssid) np = s_pass;  // keep saved password
    s_ssid = ns; s_pass = np;
    s_joined = false; s_outSince = 0; s_waitNoted = false;   // the wait starts afresh for it
    prefs.putString("ssid", s_ssid);
    prefs.putString("pass", s_pass);
    if (s_mode == Mode::Ethernet) {      // saved for when Ethernet is down
      logf("Wi-Fi \"%s\" saved; used when Ethernet is down", s_ssid.c_str());
      return;
    }
    if (s_hotspotUp) WiFi.mode(WIFI_AP_STA);
    joinFresh(0);
    s_lastRetry = millis();
    if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); }
  }
}

// While connected with a below-"Good" signal, look for a clearly stronger AP
// with the same network name and move to it.
static void roamCheck(uint32_t now) {
  if (s_roamScan) {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return;
    s_roamScan = false;
    if (n < 0) return;                       // a web-page scan took the results
    const int cur = WiFi.RSSI();
    const String curB = WiFi.BSSIDstr();
    int best = -1;
    for (int i = 0; i < n; i++) {
      if (WiFi.SSID(i) != curSsid() || WiFi.BSSIDstr(i) == curB) continue;
      if (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best)) best = i;
    }
    if (s_active) {                          // on the backup: is the main network back?
      int mainBest = -1;
      for (int i = 0; i < n; i++)
        if (WiFi.SSID(i) == s_ssid && (mainBest < 0 || WiFi.RSSI(i) > WiFi.RSSI(mainBest))) mainBest = i;
      if (mainBest >= 0 && WiFi.RSSI(mainBest) >= MAIN_BACK_DBM) {
        logf("main network \"%s\" is back (%d dBm): leaving the backup", s_ssid.c_str(), WiFi.RSSI(mainBest));
        WiFi.scanDelete();
        joinFresh(0);
        s_mode = Mode::Connecting; s_stateSince = now;
        return;
      }
    }
    if (best >= 0 && WiFi.RSSI(best) >= cur + ROAM_GAIN_DB) {
      uint8_t bssid[6]; memcpy(bssid, WiFi.BSSID(best), 6);
      const int ch = WiFi.channel(best);
      logf("roaming: %s (%d dBm) -> %s ch %d (%d dBm)", curB.c_str(), cur,
           WiFi.BSSIDstr(best).c_str(), ch, WiFi.RSSI(best));
      WiFi.scanDelete();
      WiFi.begin(curSsid().c_str(), curPass().c_str(), ch, bssid);
    } else {
      WiFi.scanDelete();
    }
    s_nextRoam = now + ROAM_EVERY_MS;
    return;
  }
  const bool mainCheck = s_active && (int32_t)(now - s_nextMainCheck) >= 0;
  if (!mainCheck) {
    if ((int32_t)(now - s_nextRoam) < 0) return;
    s_nextRoam = now + ROAM_EVERY_MS;
    if (WiFi.RSSI() >= ROAM_BELOW_DBM) return;  // signal is fine
  } else {
    s_nextMainCheck = now + MAIN_CHECK_MS;
  }
  if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) return;   // a web-page scan is running
  s_roamScan = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
}

// One step of the gateway check: ask once a second; no answer in GW_TRIES -> automatic.
static void gatewayCheck(uint32_t now) {
  const bool up = s_gwc.eth ? s_mode == Mode::Ethernet : (s_mode == Mode::Connected && WiFi.status() == WL_CONNECTED);
  if (!up) { s_gwc = {}; return; }
  if (s_gwc.tries && arpHas(s_gwc.eth, s_gwc.gw)) {
    logf("gateway %s answers", ipStr(s_gwc.gw).c_str());
    s_gwc = {}; return;
  }
  if (s_gwc.tries < GW_TRIES) { arpAsk(s_gwc.eth, s_gwc.gw); s_gwc.tries++; s_gwc.next = now + 1000; return; }
  const String ip = s_gwc.eth ? ipStr(s_fe.ip) : WiFi.localIP().toString();
  s_ipWarn = "The gateway (" + ipStr(s_gwc.gw) + ") didn't answer from the fixed address " + ip +
             ", so the device is using an automatic address until it restarts or the address is saved again.";
  logf("gateway %s didn't answer from fixed address %s: using an automatic address", ipStr(s_gwc.gw).c_str(), ip.c_str());
  const bool wasEth = s_gwc.eth;
  s_gwc = {};
  if (wasEth) { s_offEth = true; applyEthIp(); }
  else { s_offWifi = true; startStation(); s_mode = Mode::Connecting; s_stateSince = now; }
}

static uint32_t hotspotWait() { return s_joined ? WEBUI_HOTSPOT_AFTER_MS : WEBUI_HOTSPOT_JOIN_MS; }
// The hotspot may open: Wi-Fi has been missing for that long (30 s by default,
// the same as the join and lost timeouts, so then it opens at once as it always has).
static bool hotspotDue(uint32_t now) {
  if (!s_outSince) s_outSince = now;
  if (now - s_outSince + 1000 >= hotspotWait()) return true;   // (+1 s: the timeouts start a moment earlier)
  if (!s_waitNoted) {
    s_waitNoted = true;
    logf("no Wi-Fi: trying again every %lus; setup hotspot after %lu min without it",
         CONNECT_TIMEOUT_MS / 1000, (unsigned long)(hotspotWait() / 60000));
  }
  return false;
}
static void wifiBack() { s_outSince = 0; s_waitNoted = false; s_joined = true; }

void loop() {
#if WEBUI_ESP8266
  if (s_mdnsUp) MDNS.update();
  captive_dns::loop();
  hotspot_dhcp::loop();
#endif
  applyPending();
  const uint32_t now = millis();
  const bool linked = WiFi.status() == WL_CONNECTED;

  const bool ethUp = eth::hasIp();
  if (ethUp && s_mode != Mode::Ethernet) { enterEthernet(now); return; }
  if (!ethUp && s_mode == Mode::Ethernet) { leaveEthernet(now); return; }

#if !WEBUI_ESP8266 && !SOC_WIFI_SUPPORTED   // else Ethernet has the Wi-Fi's MAC address (eth.cpp): no conflict seen
  static bool wasLink = false;
  const bool link = eth::linkUp(), pluggedIn = link && !wasLink;
  wasLink = link;
  if (pluggedIn && s_wifiStarted && s_staFixed && (s_mode == Mode::Connected || s_mode == Mode::Connecting)) {
    stepAside(now); return;
  }
#endif

  if (s_gwc.on && (int32_t)(now - s_gwc.next) >= 0) gatewayCheck(now);

  switch (s_mode) {
    case Mode::Ethernet:
      // Close a hotspot that a phone was still using when Ethernet came up.
      if (s_hotspotUp && (WiFi.softAPgetStationNum() == 0 || (s_closeAt && (int32_t)(now - s_closeAt) >= 0)))
        stopHotspot();
      break;

    case Mode::Connecting:
      if (!s_wifiStarted) {              // start-up or stepAside(): Ethernet had its chance
        if (now - s_stateSince < ETH_WAIT_MS) break;
        logf("no Ethernet address after %lus", ETH_WAIT_MS / 1000);
        if (s_ssid.length()) joinFresh(s_active);   // main at start-up; after stepAside() the one in use
        else { logf("no saved Wi-Fi network"); startHotspot(); }
        break;
      }
      if (!linked && !s_outSince) s_outSince = now;
      if (s_ssid.isEmpty()) {            // Ethernet lost, nothing to join
        if (now - s_stateSince > NO_NET_HOTSPOT_MS) startHotspot();
        break;
      }
      if (linked) {
        wifiBack();
        s_mode = Mode::Connected; s_stateSince = now; s_lostSince = 0;
        logf("connected to \"%s\"%s via %s ch %d, IP %s, signal %d dBm",
             curSsid().c_str(), s_active ? " (backup)" : "", WiFi.BSSIDstr().c_str(), WiFi.channel(),
             WiFi.localIP().toString().c_str(), WiFi.RSSI());
        s_nextRoam = now + ROAM_FIRST_MS;
        s_nextMainCheck = now + MAIN_CHECK_MS;
        startMdns();
        startGatewayCheck(false);
      } else if (now - s_stateSince > CONNECT_TIMEOUT_MS) {
#if WEBUI_ESP8266
        if (s_linkUp) logf("\"%s\" let us in, but gave no address within %lus", curSsid().c_str(), CONNECT_TIMEOUT_MS / 1000);
        else
#endif
        logf("could not join \"%s\" within %lus", curSsid().c_str(), CONNECT_TIMEOUT_MS / 1000);
        if (hasBackup() && !s_triedOther) {      // try the other network before the hotspot
          s_triedOther = true;
          s_active ^= 1;
          s_stateSince = now;
          startStation();
        } else if (hotspotDue(now)) {
          startHotspot();
        } else {                                 // not yet: try the network(s) again
          s_triedOther = false;
          s_stateSince = now;
          startStation();
        }
      }
      break;

    case Mode::Connected:
      if (linked) {
        if (s_lostSince) {
          logf("link back via %s ch %d, signal %d dBm", WiFi.BSSIDstr().c_str(), WiFi.channel(), WiFi.RSSI());
          s_lostSince = 0; s_nextRoam = now + ROAM_FIRST_MS;
        }
        if (s_outSince) wifiBack();
        roamCheck(now);
      } else {
        if (!s_lostSince) { s_lostSince = now; s_rejoined = false; if (!s_outSince) s_outSince = now; logf("link lost, waiting for auto-reconnect"); }
        else if (!s_rejoined && now - s_lostSince > LOST_REJOIN_MS) {
          // Auto-reconnect retries the same AP; a fresh join picks the strongest
          // one still on the air (and drops any AP chosen by roaming).
          s_rejoined = true;
          logf("still lost; rejoining \"%s\" via the strongest access point", curSsid().c_str());
          startStation();
        }
        else if (now - s_lostSince > LOST_TIMEOUT_MS) {
          s_lostSince = 0;
          if (hasBackup()) {                     // try the other network before the hotspot
            logf("\"%s\" lost; trying \"%s\"", curSsid().c_str(), (s_active ? s_ssid : s_ssid2).c_str());
            s_active ^= 1;
            s_triedOther = true;
            s_mode = Mode::Connecting; s_stateSince = now;
            startStation();
          } else if (hotspotDue(now)) {
            startHotspot();
          } else {                               // not yet: keep trying to join
            s_mode = Mode::Connecting; s_stateSince = now;
            startStation();
          }
        }
      }
      break;

    case Mode::Hotspot:
      if (s_ssid.length() && linked) {
        const bool empty = WiFi.softAPgetStationNum() == 0;
        if (!empty && !s_closeAt) {
          s_closeAt = now + HOTSPOT_CLOSE_MS;
          logf("joined \"%s\" (IP %s); hotspot closes in %lus",
               curSsid().c_str(), WiFi.localIP().toString().c_str(), HOTSPOT_CLOSE_MS / 1000);
        }
        if (empty || (s_closeAt && (int32_t)(now - s_closeAt) >= 0)) {
          stopHotspot();
          wifiBack();
          s_mode = Mode::Connected; s_stateSince = now;
          logf("connected to \"%s\", IP %s", curSsid().c_str(), WiFi.localIP().toString().c_str());
          s_nextRoam = now + ROAM_FIRST_MS;
          s_nextMainCheck = now + MAIN_CHECK_MS;
          startMdns();
          startGatewayCheck(false);
        }
      } else if (s_closeAt) {
        s_closeAt = 0;   // lost the network again before closing; keep the hotspot
        logf("lost \"%s\" before hotspot closed; keeping hotspot", curSsid().c_str());
      } else if (s_ssid.length() && WiFi.softAPgetStationNum() == 0 &&
                 now - s_lastRetry > HOTSPOT_RETRY_MS) {
        s_lastRetry = now;
        if (hasBackup()) s_active ^= 1;          // take turns with the backup network
        logf("retrying \"%s\" (hotspot empty)", curSsid().c_str());
        startStation();
      }
      break;
  }
}

Mode mode() { return s_mode; }
const char *modeName() {
  switch (s_mode) {
    case Mode::Connecting: return "connecting";
    case Mode::Ethernet:   return "ethernet";
    case Mode::Connected:  return "connected";
    default:               return "hotspot";
  }
}
String hostname()  { return s_host; }
String savedSsid() { return s_ssid; }
String backupSsid() { return s_ssid2; }
String backupPass() { return s_pass2; }
String activeSsid() { return WiFi.status() == WL_CONNECTED ? curSsid() : String(); }
bool onBackup() { return s_active && WiFi.status() == WL_CONNECTED; }
String hotspotSsid() {
  // Factory MAC from the chip's eFuse: always valid, regardless of radio mode.
  uint8_t mac[6] = {0};
#if WEBUI_ESP8266
  WiFi.macAddress(mac);
  // Chips without their own Wi-Fi (ESP32-P4) have no Wi-Fi address: use the chip's own.
  // (Not asked for: the refusal logs an error each time, and pages ask every 2 s.)
#elif SOC_WIFI_SUPPORTED
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
#else
  esp_efuse_mac_get_default(mac);
#endif
  char buf[24]; snprintf(buf, sizeof(buf), APP_HOTSPOT_PREFIX "%02X%02X", mac[4], mac[5]);
  return buf;
}
IPAddress ip() {
  if (eth::hasIp()) return eth::ip();
  return WiFi.status() == WL_CONNECTED ? WiFi.localIP() : HOTSPOT_IP;
}
bool wifiLinked() { return WiFi.status() == WL_CONNECTED; }
int rssi() { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }
int hotspotClosesIn() {
  if (!s_closeAt) return -1;
  int32_t ms = (int32_t)(s_closeAt - millis());
  return ms > 0 ? (ms + 999) / 1000 : 0;
}

void requestConnect(const String &ssid, const String &pass) {
  webui::Lock lk(s_reqMtx);
  s_newSsid = ssid; s_newPass = pass; s_pendingConnect = true;
}
void requestForget() { s_pendingForget = true; }
void requestBackup(const String &ssid, const String &pass) {
  webui::Lock lk(s_reqMtx);
  s_newSsid2 = ssid; s_newPass2 = pass; s_pendingBackup = true;
}
void requestForgetBackup() { s_pendingForgetBackup = true; }
String savedPass() { return s_pass; }

bool setHostname(const String &name) {
  if (name.length() < 1 || name.length() > 32) return false;
  for (char c : name) {
    if (!(isalnum((unsigned char)c) || c == '-')) return false;
  }
  if (name[0] == '-' || name[name.length() - 1] == '-') return false;
  webui::Lock lk(s_reqMtx);
  s_newHost = name; s_newHost.toLowerCase(); s_pendingHost = true;
  return true;
}

String jsonEscape(const String &s) {
  String o; o.reserve(s.length() + 8);
  for (char c : s) {
    switch (c) {
      case '"':  o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n";  break;
      case '\r': o += "\\r";  break;
      case '\t': o += "\\t";  break;
      default:
        if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
        else o += c;
    }
  }
  return o;
}

String scanJson() {
  if (s_roamScan) return "{\"scanning\":true}";   // roaming check in progress; results next time
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) {             // not started yet: the loop starts it (radio calls stay on one task)
    if (s_scanRefused) { s_scanRefused = false;
      return "{\"error\":\"The device couldn't scan just now. Try again in a few seconds.\"}"; }
    s_wantScan = true;
    return "{\"scanning\":true}";
  }
  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true}";

#if WEBUI_ESP8266
  {  // which ones (name, channel, signal), to compare with what other devices see
    char heard[100] = ""; size_t at = 0;
    for (int i = 0; i < n && at < sizeof(heard) - 1; i++)
      at += snprintf(heard + at, sizeof(heard) - at, "%s%.12s ch%d %d", i ? ", " : ": ",
                     WiFi.SSID(i).length() ? WiFi.SSID(i).c_str() : "(hidden)", WiFi.channel(i), WiFi.RSSI(i));
    logf("scan: %d access point(s) heard (2.4 GHz only)%s", n, heard);
  }
#endif
  // de-duplicate by SSID, keep strongest
  String out = "{\"networks\":[";
  bool first = true;
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool dup = false;
    int aps = 0;
    for (int j = 0; j < n; j++) if (WiFi.SSID(j) == ssid) aps++;
    for (int j = 0; j < n; j++) {
      if (j != i && WiFi.SSID(j) == ssid &&
          (WiFi.RSSI(j) > WiFi.RSSI(i) || (WiFi.RSSI(j) == WiFi.RSSI(i) && j < i))) { dup = true; break; }
    }
    if (dup) continue;
    if (!first) out += ',';
    first = false;
    out += "{\"ssid\":\"" + jsonEscape(ssid) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
           ",\"ch\":" + String(WiFi.channel(i)) + ",\"aps\":" + String(aps) +
           ",\"open\":" + (WiFi.encryptionType(i) == WEBUI_AUTH_OPEN ? "true" : "false") + "}";
  }
  out += "]}";
  WiFi.scanDelete();
  return out;
}

// ---- fixed addresses ----------------------------------------------------------------

static String fixedJson(const Fixed *f) {
  if (!f || !f->ip) return "{\"ip\":\"\"}";
  return "{\"ip\":\"" + ipStr(f->ip) + "\",\"gw\":\"" + ipStr(f->gw) + "\",\"mask\":\"" + ipStr(f->mask) +
         "\",\"dns\":\"" + ipStr(f->dns) + "\"}";
}

String ipJson() {
  String j = "{\"main\":{\"ssid\":\"" + jsonEscape(s_ssid) + "\",\"fixed\":" + fixedJson(fixedFor(s_ssid)) + "}";
  if (s_ssid2.length()) j += ",\"backup\":{\"ssid\":\"" + jsonEscape(s_ssid2) + "\",\"fixed\":" + fixedJson(fixedFor(s_ssid2)) + "}";
  if (eth::started()) j += ",\"eth\":{\"fixed\":" + fixedJson(&s_fe) + "}";
  // what the connection in use has now
  String via; IPAddress ip, gw, mask, dns;
  if (s_mode == Mode::Ethernet) { via = "eth"; ip = eth::ip(); gw = eth::gateway(); mask = eth::subnet(); dns = eth::dns(); }
  else if (WiFi.status() == WL_CONNECTED) {
    via = s_active ? "backup" : "main";
    ip = WiFi.localIP(); gw = WiFi.gatewayIP(); mask = WiFi.subnetMask(); dns = WiFi.dnsIP();
  }
  j += ",\"cur\":{\"via\":\"" + via + "\"";
  if (via.length()) j += ",\"ip\":\"" + ip.toString() + "\",\"gw\":\"" + gw.toString() + "\",\"mask\":\"" + mask.toString() + "\",\"dns\":\"" + dns.toString() + "\"";
  j += "},\"warn\":\"" + jsonEscape(s_ipWarn) + "\"}";
  return j;
}

String ipBackupJson() {
  String j = "[";
  for (const Fixed &f : s_fw) {
    if (!f.ip || (String(f.ssid) != s_ssid && String(f.ssid) != s_ssid2)) continue;
    if (j.length() > 1) j += ',';
    String o = fixedJson(&f); o.remove(0, 1);
    j += "{\"ssid\":\"" + jsonEscape(f.ssid) + "\"," + o;
  }
  if (s_fe.ip) { if (j.length() > 1) j += ','; String o = fixedJson(&s_fe); o.remove(0, 1); j += "{\"eth\":1," + o; }
  return j + "]";
}

static bool parseIp(const String &s, uint32_t &out) {
  IPAddress a; String t = s; t.trim();
  if (t.isEmpty()) { out = 0; return true; }
  if (!a.fromString(t)) return false;
#if !WEBUI_ESP8266
  if (a.type() != IPv4) return false;
#endif
  out = (uint32_t)a; return true;
}

String setFixedIp(const String &ssid, bool ethIf, const String &ipS, const String &gwS,
                  const String &maskS, const String &dnsS, bool check, bool now) {
  Fixed nf = {};
  if (!ethIf) {
    if (ssid.isEmpty() || ssid.length() > 32) return "Pick a saved network.";
    strlcpy(nf.ssid, ssid.c_str(), sizeof(nf.ssid));
  }
  if (!parseIp(ipS, nf.ip)) return "The address isn't valid (like 192.168.1.50).";
  if (nf.ip) {
    if (!parseIp(gwS, nf.gw)) return "The gateway isn't valid (the router's address, like 192.168.1.1). Leave it blank for none.";
    if (!parseIp(maskS, nf.mask) || !nf.mask) return "Enter the subnet mask (usually 255.255.255.0).";
    if (!parseIp(dnsS, nf.dns)) return "The DNS server isn't valid. Leave it blank if unsure.";
    const uint32_t m = ntohl(nf.mask);
    if (m == 0xFFFFFFFF || (m & (~m >> 1))) return "The subnet mask isn't valid (usually 255.255.255.0).";
    if (nf.gw && (nf.ip & nf.mask) != (nf.gw & nf.mask)) return "The gateway must be on the same network as the address (check the subnet mask).";
    const uint32_t host = ntohl(nf.ip) & ~m;
    if (host == 0 || host == (~m)) return "That address is reserved on its network; pick another.";
    if (nf.ip == nf.gw) return "The address can't be the gateway's.";
  }
  // Something else on that address? Only when that connection is in use.
  const bool inUse = ethIf ? s_mode == Mode::Ethernet
                           : (WiFi.status() == WL_CONNECTED && ssid == curSsid() && s_mode != Mode::Ethernet);
  const uint32_t mine = ethIf ? (uint32_t)eth::ip() : (uint32_t)WiFi.localIP();
  // (The ESP8266 can't wait for the answer inside a web handler, so it skips this check.)
  if (check && nf.ip && inUse && nf.ip != mine && !WEBUI_ESP8266) {
    String mac;
    for (int i = 0; i < 3 && mac.isEmpty(); i++) {
      arpAsk(ethIf, nf.ip);
      for (int k = 0; k < 5 && !arpHas(ethIf, nf.ip, &mac); k++) delay(100);
    }
    if (mac.length()) return "Something else answers on " + ipStr(nf.ip) + " (" + mac + "). Pick another address.";
  }
  if (ethIf) {
    s_fe = nf; prefs.putBytes("ipe", &s_fe, sizeof(Fixed));
  } else {
    // Its own slot, else one not used by the main or backup network.
    int slot = -1;
    for (int i = 0; i < 2 && slot < 0; i++) if (ssid == s_fw[i].ssid) slot = i;
    for (int i = 0; i < 2 && slot < 0; i++) if (!s_fw[i].ip || (String(s_fw[i].ssid) != s_ssid && String(s_fw[i].ssid) != s_ssid2)) slot = i;
    if (slot < 0) return "Save that network first.";
    if (!nf.ip) memset(&nf, 0, sizeof(nf));
    s_fw[slot] = nf;
    prefs.putBytes(slot ? "ipw1" : "ipw0", &s_fw[slot], sizeof(Fixed));
  }
  logf("%s: %s", ethIf ? "Ethernet" : ssid.c_str(), nf.ip ? ("fixed address " + ipStr(nf.ip) + " saved").c_str() : "automatic address");
  // Ethernet's setting applies at once; Wi-Fi's at the next join, or now (rejoining)
  // if that network is in use or the device fell back to an automatic address.
  if (!now) return "";
  if (!ethIf && (inUse || s_offWifi)) s_pendingRejoin = true;
  s_pendingIp = true;
  return "";
}

void clearFixedIps() {
  memset(s_fw, 0, sizeof(s_fw)); memset(&s_fe, 0, sizeof(s_fe));
  prefs.remove("ipw0"); prefs.remove("ipw1"); prefs.remove("ipe");
  s_pendingRejoin = s_staFixed; s_pendingIp = true;
  logf("fixed addresses cleared: automatic everywhere");
}

String ipWarning() { return s_ipWarn; }

}  // namespace net
