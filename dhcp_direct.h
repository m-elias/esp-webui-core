// esp-webui-core — turns a DHCP answer into one sent straight to the phone (no hardware: testable)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace dhcp_direct {

// Offsets in an Ethernet frame with a 20-byte IP header
static const size_t AT_IP = 14, AT_UDP = 34, AT_DHCP = 42, AT_YIADDR = AT_DHCP + 16, AT_MAC = AT_DHCP + 28,
                    AT_OPTS = AT_DHCP + 240;

inline uint32_t sum16(const uint8_t *d, size_t n, uint32_t s) {
  for (size_t i = 0; i + 1 < n; i += 2) s += (uint32_t)(d[i] << 8 | d[i + 1]);
  if (n & 1) s += (uint32_t)d[n - 1] << 8;
  return s;
}
inline uint16_t fold(uint32_t s) { while (s >> 16) s = (s & 0xFFFF) + (s >> 16); return (uint16_t)~s; }

// f: the server's frame. Its Ethernet header is written afresh (the radio code reuses those bytes
// when it sends): to the phone's own MAC, from ours. Inside, the IP address becomes
// 255.255.255.255, which a phone without an address accepts. Access points do the same.
inline bool make(uint8_t *f, size_t len, const uint8_t *ourMac) {
  if (len < AT_OPTS) return false;
  const size_t ipLen = (size_t)f[AT_IP + 2] << 8 | f[AT_IP + 3];
  if (ipLen < 28 || AT_IP + ipLen > len) return false;
  const size_t udpLen = ipLen - 20;
  memcpy(f, f + AT_MAC, 6);
  memcpy(f + 6, ourMac, 6);
  f[12] = 0x08; f[13] = 0x00;
  memset(f + AT_IP + 16, 0xFF, 4);
  f[AT_IP + 10] = f[AT_IP + 11] = 0;
  const uint16_t ic = fold(sum16(f + AT_IP, 20, 0));
  f[AT_IP + 10] = ic >> 8; f[AT_IP + 11] = ic & 0xFF;
  f[AT_UDP + 6] = f[AT_UDP + 7] = 0;
  uint16_t uc = fold(sum16(f + AT_UDP, udpLen, sum16(f + AT_IP + 12, 8, 17 + (uint32_t)udpLen)));
  if (!uc) uc = 0xFFFF;
  f[AT_UDP + 6] = uc >> 8; f[AT_UDP + 7] = uc & 0xFF;
  return true;
}

}  // namespace dhcp_direct
