// esp-webui-core — firmware updates over the network, ESP8266 version (see ota.h).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Differences from the ESP32 (ota.cpp):
//  - There is one app slot. The upload goes to flash space after the running firmware and
//    the bootloader copies it over on the next start. No "previous version", no
//    automatic rollback, no way to switch back: a bad build needs a USB re-flash.
//    (The Update page hides the "previous version" card when `other.hasImage` is false.)
//  - The page tells "installed" from "not started" by `running.label`; here that is the
//    firmware's own MD5, so it changes whenever different firmware is running.
#if defined(ESP8266)
#include "devlog.h"
#include "ota.h"
#include "restarts.h"
#include "webui.h"
#include "webui_config.h"
#include "platform.h"
#include <Updater.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

// Every firmware image of this project carries this text (in flash), so the uploader can
// refuse a .bin that isn't this project's and show its version.
extern "C" const char APP_FW_MARKER_STR[] PROGMEM __attribute__((used)) = APP_FW_MARKER "=" FW_VERSION;

namespace ota {

static bool     s_restartAt = false;
static uint32_t s_restartAtMs = 0;
static size_t   s_bytes = 0;
static bool     s_packed = false;           // the upload is gzipped: the boot loader unpacks it
static size_t   s_stage = 0;                // where in flash the upload is kept until the restart
static uint8_t  s_tail[4];                  // its last 4 bytes (a gzip file ends in the unpacked size)
static String   s_label;                    // this firmware's MD5 (first 8 characters)

static const char MARK[] = APP_FW_MARKER;
static size_t   s_markPos = 0;
static bool     s_inVersion = false;
static String   s_newVersion;

static void scanForMarker(const uint8_t *d, size_t n) {
  const size_t L = sizeof(MARK) - 1;
  for (size_t i = 0; i < n; i++) {
    const char c = (char)d[i];
    if (s_inVersion) {
      if (c == 0 || s_newVersion.length() >= 40) { s_inVersion = false; s_markPos = 0; }
      else s_newVersion += c;
      continue;
    }
    if (!s_newVersion.isEmpty()) return;
    if (s_markPos < L) {
      s_markPos = (c == MARK[s_markPos]) ? s_markPos + 1 : (c == MARK[0] ? 1 : 0);
    } else {
      if (c == '=') { s_inVersion = true; s_newVersion = ""; }
      s_markPos = (c == MARK[0]) ? 1 : 0;
    }
  }
}

// The ESP8266 Updater has no abort(): end() without evenIfRemaining gives the update up and resets it.
static void abortUpdate() { Update.end(false); }

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  devlog::add("ota", buf);
}

void begin() {
  s_label = ESP.getSketchMD5().substring(0, 8);
  // The version shown is read from the marker itself: that use keeps the marker in the image.
  // Unused, the linker dropped it (--gc-sections, `used` doesn't stop that) and the Update page
  // refused the build's own .bin ("no version marker found").
  char ver[48];
  strncpy_P(ver, APP_FW_MARKER_STR + sizeof(APP_FW_MARKER "=") - 1, sizeof(ver) - 1);
  ver[sizeof(ver) - 1] = 0;
  logf("version %s (%s), %u KB free for updates", ver, s_label.c_str(), (unsigned)(ESP.getFreeSketchSpace() / 1024));
}

void loop(bool) {
  if (s_restartAt && (int32_t)(millis() - s_restartAtMs) >= 0) {
    logf("restarting");
    Serial.flush();
    delay(100);
    webui::appBeforeRestart();
    ESP.restart();
  }
}

void scheduleRestart(uint32_t delayMs) {
  s_restartAtMs = millis() + delayMs;
  s_restartAt = true;
}

String uploadStart(const String &filename, size_t contentLength) {
  s_bytes = 0;
  s_markPos = 0; s_inVersion = false; s_newVersion = "";
  String lower = filename; lower.toLowerCase();
  if (!lower.endsWith(".bin")) return "Please choose a firmware .bin file.";
  const size_t room = ESP.getFreeSketchSpace();
  if (contentLength && contentLength > room) {
    return "File is too big for the update space (" + String(contentLength / 1024) + " KB > " + String(room / 1024) + " KB).";
  }
  if (Update.isRunning()) abortUpdate();
  Update.runAsync(true);                       // called from the web server's callbacks
  // Kept at the far end of the free space, so installing doesn't write over what it still has to read.
  const size_t size = contentLength ? contentLength : room;
  s_stage = ESP.getSketchSize() + room - size;
  s_packed = false;
  if (!Update.begin(size)) return "Could not start update: " + Update.getErrorString();
  logf("receiving %s (%u bytes)", filename.c_str(), (unsigned)contentLength);
  return "";
}

String uploadChunk(uint8_t *data, size_t len, size_t index) {
  if (index == 0) {
    s_packed = len >= 8 && data[0] == 0x1F && data[1] == 0x8B;   // its header carries the marker
    if (len < 8 || (data[0] != 0xE9 && !s_packed)) {
      abortUpdate();
      return "This isn't ESP8266 firmware (bad header).";
    }
  }
  if (len >= 4) memcpy(s_tail, data + len - 4, 4);
  else { memmove(s_tail, s_tail + len, 4 - len); memcpy(s_tail + 4 - len, data, len); }
  scanForMarker(data, len);
  if (Update.write(data, len) != len) {
    String e = "Write failed: " + Update.getErrorString();
    abortUpdate();
    return e;
  }
  s_bytes += len;
  return "";
}

String uploadFinish() {
  if (s_newVersion.isEmpty()) {
    abortUpdate();
    return "This .bin isn't " APP_NAME " firmware for this board (no version marker found).";
  }
  if (s_packed) {
    const size_t full = s_tail[0] | (size_t)s_tail[1] << 8 | (size_t)s_tail[2] << 16 | (size_t)s_tail[3] << 24;
    if (full < 100000 || full + 2 * 4096 > s_stage) {
      abortUpdate();
      return "This firmware is too big for this board once unpacked (" + String(full / 1024) + " KB).";
    }
  }
  if (!Update.end(true)) {
    String e = "Update failed: " + Update.getErrorString();
    logf("%s", e.c_str());
    return e;
  }
  logf("received %s (%u bytes) OK; it will start after the restart", s_newVersion.c_str(), (unsigned)s_bytes);
  return "";
}

void uploadAbort() { if (Update.isRunning()) abortUpdate(); }
size_t uploadedBytes() { return s_bytes; }

String infoJson() {
  String j = "{";
  j += "\"version\":\"" FW_VERSION "\",";
  j += "\"built\":\"" __DATE__ " " __TIME__ "\",";
  j += "\"chip\":\"ESP8266, " + String(ESP.getFlashChipRealSize() / 1048576) + " MB flash\",";
  j += "\"uptime\":" + String(millis() / 1000) + ",";
  j += restarts::json() + ",";
  j += "\"log\":" + String(devlog::on() ? "true" : "false") + ",";
  j += "\"pendingVerify\":false,";
  j += "\"running\":{\"label\":\"" + s_label + "\",\"size\":" + String(ESP.getSketchSize()) + ",\"hasImage\":true,\"version\":\"" FW_VERSION "\"},";
  j += "\"other\":{\"size\":" + String(ESP.getFreeSketchSpace()) + ",\"hasImage\":false}";
  j += "}";
  return j;
}

String rollBackNow() {
  return "This board keeps one firmware only. To go back, upload the older firmware file.";
}

}  // namespace ota
#endif
