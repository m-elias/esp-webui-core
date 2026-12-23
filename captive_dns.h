// esp-webui-core — catch-all DNS for the setup hotspot (with logging)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <IPAddress.h>

namespace captive_dns {
bool start(const IPAddress &ip);
void stop();
void setLogging(bool on);
void loop();      // ESP8266 only: answers waiting queries (no-op on ESP32, which answers by callback)
}
