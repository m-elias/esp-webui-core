// Device log: the last few notes (Wi-Fi, updates, sign-in, restarts, memory drops) kept
// in a fixed block of memory and shown on the Update page, for devices with no other
// log page and no USB cable plugged in. WEBUI_LOG_LINES lines of up to 96 characters
// (default 40, about 4 KB); 0 turns it off (e.g. a project with its own log page).
#pragma once
#include <Arduino.h>

namespace devlog {
void add(const char *tag, const char *msg);   // also printed on the serial port
String json();                                // [[seconds since start, "tag: text"], ...] oldest first
bool on();
}
