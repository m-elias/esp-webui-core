// esp-webui-core — ESP8266: keeps the setup hotspot's DHCP server working, and says what it does
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#if defined(ESP8266)
namespace hotspot_dhcp {
void start();     // the hotspot has just been started
void stop();
void loop();
}
#endif
