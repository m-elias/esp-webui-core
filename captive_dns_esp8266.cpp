// esp-webui-core — catch-all DNS for the setup hotspot, ESP8266 version.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Same answers as captive_dns.cpp (every A query gets the hotspot IP, other types an
// empty NOERROR reply), but read from loop() with WiFiUDP because the ESP8266 has no
// AsyncUDP.
#if defined(ESP8266)
#include "captive_dns.h"
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

namespace captive_dns {

static WiFiUDP   udp;
static IPAddress s_ip;
static bool      s_running = false;

static size_t buildReply(const uint8_t *q, size_t len, uint8_t *r, size_t rmax) {
  if (len < 12 + 5 || (q[2] & 0x80)) return 0;                    // too short, or a response
  if (((q[4] << 8) | q[5]) != 1) return 0;                        // one question only
  size_t i = 12;
  while (i < len && q[i] != 0) {
    const uint8_t l = q[i];
    if ((l & 0xC0) || i + 1 + l >= len) return 0;
    i += 1 + l;
  }
  if (i + 5 > len) return 0;
  const size_t qEnd = i + 5;
  const uint16_t qtype = (q[i + 1] << 8) | q[i + 2];
  const size_t qLen = qEnd - 12;
  if (12 + qLen + 16 > rmax) return 0;
  memcpy(r, q, 12 + qLen);
  r[2] = 0x84 | (q[2] & 0x01);
  r[3] = 0x00;
  r[6] = 0; r[7] = 0; r[8] = 0; r[9] = 0; r[10] = 0; r[11] = 0;
  size_t o = 12 + qLen;
  if (qtype == 1 || qtype == 255) {
    r[7] = 1;
    const uint8_t ans[] = { 0xC0, 0x0C, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x3C, 0x00, 0x04,
                            s_ip[0], s_ip[1], s_ip[2], s_ip[3] };
    memcpy(r + o, ans, sizeof(ans));
    o += sizeof(ans);
  }
  return o;
}

void loop() {
  if (!s_running) return;
  for (int n = 0; n < 4; n++) {                                   // a few queries per pass
    const int len = udp.parsePacket();
    if (len <= 0) return;
    uint8_t q[160], r[160 + 16];
    if (len > (int)sizeof(q)) { udp.flush(); continue; }
    udp.read(q, len);
    const size_t o = buildReply(q, len, r, sizeof(r));
    if (!o) continue;
    udp.beginPacket(udp.remoteIP(), udp.remotePort());
    udp.write(r, o);
    udp.endPacket();
  }
}

bool start(const IPAddress &ip) {
  s_ip = ip;
  if (s_running) return true;
  if (!udp.begin(53)) { Serial.printf("[%7.1fs] dns: failed to listen on port 53\r\n", millis() / 1000.0); return false; }
  s_running = true;
  return true;
}

void stop() {
  if (!s_running) return;
  udp.stop();
  s_running = false;
}

void setLogging(bool) {}

}  // namespace captive_dns
#endif
