// esp-webui-core — what differs between the ESP32 and the ESP8266, in one place.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Core files include this instead of <Preferences.h> / <mutex>, so the same code builds
// for both chips. The ESP8266 has one core and no real threads: the "mutex" is a no-op
// there (the web server's callbacks and loop() never run at the same moment).
#pragma once
#include <Arduino.h>

#if defined(ESP8266)
  #define WEBUI_ESP8266 1
  #include <LittleFS.h>
  #include <user_interface.h>
  #include "prefs_esp8266.h"
  namespace webui {
    struct Mutex { void lock() {} void unlock() {} };
    struct Lock  { explicit Lock(Mutex &) {} };
  }
  typedef int portMUX_TYPE;
  #define portMUX_INITIALIZER_UNLOCKED 0
  #define portENTER_CRITICAL(x) ((void)0)
  #define portEXIT_CRITICAL(x)  ((void)0)
  // Flash strings: a plain read of a PROGMEM pointer works but is slow; copy with *_P.
  #define WEBUI_MEMCPY_P memcpy_P
  inline uint32_t webuiRandom() { return ESP.random(); }
  inline uint32_t webuiFreeHeap() { return ESP.getFreeHeap(); }
  inline uint32_t webuiMaxBlock() { return ESP.getMaxFreeBlockSize(); }
#else
  #define WEBUI_ESP8266 0
  #include <mutex>
  #include <Preferences.h>
  #include <esp_random.h>
  namespace webui { using Mutex = std::mutex; using Lock = std::lock_guard<std::mutex>; }
  #define WEBUI_MEMCPY_P memcpy
  inline uint32_t webuiRandom() { return esp_random(); }
#endif
