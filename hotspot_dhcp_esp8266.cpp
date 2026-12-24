// esp-webui-core — ESP8266: the setup hotspot's DHCP server (the core's own) with two helpers.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// 1. The radio library restarts the hotspot on its own a moment after softAP(), and the server
//    keeps the address it saw when it started. So it is started again once the hotspot is settled.
// 2. The server answers by broadcast only. A phone that asks again after an answer didn't hear
//    it: from then on each answer is also sent straight to that phone.
// Every step a phone takes is logged, so the log shows where one gets stuck.
#if defined(ESP8266)
#include "hotspot_dhcp_esp8266.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LwipDhcpServer.h>
#include <lwip/netif.h>
#include <lwip/pbuf.h>
#include "devlog.h"

extern netif netif_git[2];
extern void (*phy_capture)(int netif_idx, const char *data, size_t len, int out, int success);

namespace hotspot_dhcp {

static const uint32_t SETTLE_MS = 1000;
static bool     s_on = false, s_settled = false;
static uint32_t s_since = 0;

// DHCP inside an Ethernet frame (the server's and phones' IP headers are 20 bytes)
static const size_t AT_IP = 14, AT_UDP = 34, AT_DHCP = 42, AT_YIADDR = AT_DHCP + 16, AT_MAC = AT_DHCP + 28,
                    AT_OPTS = AT_DHCP + 240;

struct Seen { uint8_t type, mac[6], ip[4]; bool out, ok, direct; };
static Seen s_q[8];                       // waiting to be logged
static uint8_t s_qn = 0;
static uint8_t *s_copy = nullptr;         // an answer to send again, straight to the phone
static size_t   s_copyLen = 0;
static uint8_t  s_askMac[6];              // the phone that asked last,
static uint8_t  s_asks = 0;               // and how often it has started over

static uint8_t dhcpType(const uint8_t *d, size_t len) {
  for (size_t i = AT_OPTS; i + 2 < len && d[i] != 255;) {
    if (d[i] == 0) { i++; continue; }
    if (d[i] == 53) return d[i + 2];
    i += 2 + d[i + 1];
  }
  return 0;
}

// Called by the network code for every frame in or out: only note things here, loop() acts.
static void capture(int idx, const char *data, size_t len, int out, int success) {
  const uint8_t *d = (const uint8_t *)data;
  if (idx != SOFTAP_IF || len < AT_OPTS + 3) return;
  if (d[12] != 0x08 || d[13] != 0x00 || d[AT_IP] != 0x45 || d[AT_IP + 9] != 17) return;
  const uint8_t from = d[AT_UDP + 1], to = d[AT_UDP + 3];
  if (d[AT_UDP] || d[AT_UDP + 2] || (from != 67 && from != 68) || (to != 67 && to != 68)) return;
  const uint8_t type = dhcpType(d, len);
  const bool direct = out && !(d[0] & 1);
  if (s_qn < sizeof s_q / sizeof s_q[0]) {
    Seen &s = s_q[s_qn++];
    s.type = type; s.out = out; s.ok = success; s.direct = direct;
    memcpy(s.mac, d + AT_MAC, 6);
    memcpy(s.ip, d + AT_YIADDR, 4);
  }
  if (!out && type == 1) {                                        // DISCOVER: starting (over)
    if (memcmp(s_askMac, d + AT_MAC, 6)) { memcpy(s_askMac, d + AT_MAC, 6); s_asks = 0; }
    if (s_asks < 255) s_asks++;
  }
  if (out && !direct && s_asks > 1 && !s_copy && !memcmp(s_askMac, d + AT_MAC, 6)) {
    s_copy = (uint8_t *)malloc(len);
    if (s_copy) { memcpy(s_copy, d, len); memcpy(s_copy, d + AT_MAC, 6); s_copyLen = len; }
  }
}

static const char *name(uint8_t t) {
  switch (t) {
    case 1: return "asks for an address";
    case 2: return "offered";
    case 3: return "accepts the offer";
    case 4: return "declined the address";
    case 5: return "given";
    case 6: return "refused";
    case 7: return "gave its address back";
    default: return "other message";
  }
}

void start() {
  s_on = true; s_settled = false; s_since = millis(); s_asks = 0;
  phy_capture = capture;
}

void stop() {
  s_on = false;
  phy_capture = nullptr;
  free(s_copy); s_copy = nullptr;
  s_qn = 0;
}

void loop() {
  if (!s_on) return;
  if (!s_settled && millis() - s_since >= SETTLE_MS) {
    s_settled = true;
    DhcpServer &server = WiFi.softAPDhcpServer();
    const bool was = server.isRunning();
    server.end();
    const bool ok = server.begin();
    char b[96];
    snprintf(b, sizeof b, "server %s (it was %s), address %s", ok ? "running" : "FAILED to start", was ? "running" : "not running",
             IPAddress(ip_2_ip4(&netif_git[SOFTAP_IF].ip_addr)->addr).toString().c_str());
    devlog::add("dhcp", b);
  }
  if (s_copy) {
    struct netif *n = &netif_git[SOFTAP_IF];
    struct pbuf *p = pbuf_alloc(PBUF_RAW, s_copyLen, PBUF_RAM);
    if (p) {
      pbuf_take(p, s_copy, s_copyLen);
      if (netif_is_up(n) && n->linkoutput) n->linkoutput(n, p);
      pbuf_free(p);
    }
    free(s_copy); s_copy = nullptr;
  }
  if (s_qn) {
    Seen q[8];
    const uint8_t n = s_qn;
    memcpy(q, s_q, sizeof(Seen) * n);
    s_qn = 0;
    for (uint8_t i = 0; i < n; i++) {
      const Seen &s = q[i];
      char b[112], ip[20] = "";
      if (s.out && s.type != 6) snprintf(ip, sizeof ip, " %u.%u.%u.%u", s.ip[0], s.ip[1], s.ip[2], s.ip[3]);
      snprintf(b, sizeof b, "phone %02X:%02X:%02X:%02X:%02X:%02X %s%s%s%s", s.mac[0], s.mac[1], s.mac[2], s.mac[3], s.mac[4], s.mac[5],
               name(s.type), ip, s.direct ? " (sent directly)" : "", s.ok ? "" : s.out ? " - NOT SENT" : " - DROPPED, out of memory");
      devlog::add("dhcp", b);
    }
  }
}

}  // namespace hotspot_dhcp
#endif
