// esp-webui-core — restart record, ESP8266 version (see restarts.h).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Same idea as restarts.cpp: the running figures live in the RTC user memory (it keeps
// its contents through a crash, watchdog or software restart, not a power cut), and the
// last 5 restarts are kept in flash. The ESP8266 has no core dump, no "lowest free
// memory" counter (it is sampled once a second) and no chip clock beyond millis().
#if defined(ESP8266)
#include "restarts.h"
#include "devlog.h"
#include "platform.h"
#include "webui.h"           // memLowest()
#include <time.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

namespace restarts {

struct Rtc {
  uint32_t magic;
  uint32_t upSec, minHeap, minBlock;
  char     why[16];       // planned restart: what asked for it
  uint32_t epoch;         // Unix time at the last update, 0 = clock not set
  char     ver[16];
  uint32_t check;
};
static Rtc s_rtc;
static const uint32_t MAGIC = 0x57554938;       // "WUI8"
static const uint32_t RTC_WORD = 32;            // offset in the RTC user memory, in 4-byte words: the first 32 hold
                                                // the updater's "install this" note for the boot loader, so never lower

struct Rec {
  uint8_t  reason, known;
  char     why[16];
  uint32_t upSec, minHeap, minBlock, at;
  char     crash[96];
  char     ver[16];
};
static const int KEEP = 5;
static Rec s_recs[KEEP];
static int s_n = 0;
static uint32_t s_lastMs = 0, s_upSec = 0;
static bool s_atDone = false;
static const uint32_t CLOCK_OK = 1700000000;
static const char *KEY = "recs1";

static uint32_t sum(const Rtc &r) {
  const uint32_t *w = (const uint32_t *)&r;
  uint32_t c = 0x9E3779B9;
  for (size_t i = 0; i < (sizeof(Rtc) - 4) / 4; i++) c = (c ^ w[i]) * 16777619u;
  return c;
}
static void rtcSave() { s_rtc.check = sum(s_rtc); ESP.rtcUserMemoryWrite(RTC_WORD, (uint32_t *)&s_rtc, sizeof(Rtc)); }
static bool rtcLoad() {
  return ESP.rtcUserMemoryRead(RTC_WORD, (uint32_t *)&s_rtc, sizeof(Rtc)) && s_rtc.magic == MAGIC && s_rtc.check == sum(s_rtc);
}
static void rtcStart() {
  memset(&s_rtc, 0, sizeof s_rtc);
  s_rtc.magic = MAGIC;
  s_rtc.minHeap = s_rtc.minBlock = 0xFFFFFFFFu;
  strlcpy(s_rtc.ver, FW_VERSION, sizeof s_rtc.ver);
  rtcSave();
}

static bool isBad(uint8_t r) { return r == REASON_WDT_RST || r == REASON_EXCEPTION_RST || r == REASON_SOFT_WDT_RST; }
static const char *reasonText(uint8_t r, const char *why) {
  switch (r) {
    case REASON_DEFAULT_RST:      return "Power on";
    case REASON_WDT_RST:          return "Hung (hardware watchdog)";
    case REASON_EXCEPTION_RST:    return "Crashed";
    case REASON_SOFT_WDT_RST:     return "Hung (watchdog)";
    case REASON_SOFT_RESTART:     return why[0] ? why : "Restarted by the firmware";
    case REASON_DEEP_SLEEP_AWAKE: return "Woke from sleep";
    case REASON_EXT_SYS_RST:      return "Reset pin";
    default:                      return "Restarted";
  }
}

static void save() {
  Preferences p;
  if (!p.begin("wuirst", false)) return;
  p.putBytes(KEY, s_recs, sizeof(Rec) * s_n);
  p.end();
}

bool dump(size_t &, size_t &) { return false; }

void begin() {
  const rst_info *ri = ESP.getResetInfoPtr();
  const uint8_t reason = ri ? (uint8_t)ri->reason : (uint8_t)REASON_DEFAULT_RST;
  const bool valid = rtcLoad();
  Rec now = {};
  now.reason = reason;
  if (reason != REASON_DEFAULT_RST && valid) {
    now.known = 1;
    now.upSec = s_rtc.upSec; now.minHeap = s_rtc.minHeap; now.minBlock = s_rtc.minBlock;
    if (reason == REASON_SOFT_RESTART) memcpy(now.why, s_rtc.why, sizeof now.why - 1);
    memcpy(now.ver, s_rtc.ver, sizeof now.ver - 1);
  }
  if (valid && s_rtc.epoch >= CLOCK_OK) now.at = s_rtc.epoch;
  s_atDone = now.at != 0;
  if (reason == REASON_EXCEPTION_RST && ri) {
    // Read with the build's .elf and xtensa addr2line: epc1 is where it stopped.
    snprintf(now.crash, sizeof now.crash, "cause %u | epc1 0x%08x | excvaddr 0x%08x | depc 0x%08x",
             (unsigned)ri->exccause, (unsigned)ri->epc1, (unsigned)ri->excvaddr, (unsigned)ri->depc);
    devlog::add("crash report", now.crash);
  }
  Preferences p;
  p.begin("wuirst", false);
  s_n = p.getBytes(KEY, s_recs, sizeof s_recs) / sizeof(Rec);
  if (s_n > KEEP) s_n = KEEP;
  // A new firmware starts a new history: ordinary restarts are dropped, crashes are kept.
  const String build = String(__DATE__ " " __TIME__);
  if (p.getString("build", "") != build) {
    int k = 0;
    for (int i = 0; i < s_n; i++) if (isBad(s_recs[i].reason)) s_recs[k++] = s_recs[i];
    s_n = k;
    p.putString("build", build);
  }
  p.end();
  memmove(&s_recs[1], &s_recs[0], sizeof(Rec) * (KEEP - 1));
  s_recs[0] = now;
  if (s_n < KEEP) s_n++;
  save();
  char b[96];
  if (now.known) snprintf(b, sizeof b, "%s after %lu s, lowest free memory %lu KB", reasonText(now.reason, now.why),
                          (unsigned long)now.upSec, (unsigned long)(now.minHeap / 1024));
  else snprintf(b, sizeof b, "%s", reasonText(now.reason, now.why));
  devlog::add("restart", b);
  rtcStart();
}

void loop() {
  const uint32_t ms = millis();
  if (ms - s_lastMs < 1000) return;
  s_upSec += (ms - s_lastMs) / 1000;
  s_lastMs = ms - ((ms - s_lastMs) % 1000);
  s_rtc.upSec = s_upSec;
  // The web server's lowest (it also checks around each request, where the dips are), not
  // just this once-a-second look, which missed them: the page showed "low" above "free".
  const uint32_t fh = webui::memLowest(), fb = ESP.getMaxFreeBlockSize();
  if (fh < s_rtc.minHeap) s_rtc.minHeap = fh;
  if (fb < s_rtc.minBlock) s_rtc.minBlock = fb;
  const time_t t = time(nullptr);
  if (t >= (time_t)CLOCK_OK) {
    s_rtc.epoch = (uint32_t)t;
    if (!s_atDone) { s_atDone = true; s_recs[0].at = (uint32_t)t - s_upSec; save(); }
  }
  rtcSave();
}

void because(const char *why) {
  strlcpy(s_rtc.why, why, sizeof s_rtc.why);
  rtcSave();
}

String json() {
  const uint32_t free = ESP.getFreeHeap();
  uint32_t low = webui::memLowest();
  if (s_rtc.minHeap < low) low = s_rtc.minHeap;
  if (free < low) low = free;                        // "low" is never above "free"
  String j = "\"heap\":{\"free\":" + String(free) + ",\"min\":" + String(low) +
             ",\"block\":" + String(ESP.getMaxFreeBlockSize()) + "},\"restarts\":[";
  for (int i = 0; i < s_n; i++) {
    const Rec &r = s_recs[i];
    if (i) j += ",";
    j += "{\"why\":\"" + String(reasonText(r.reason, r.why)) + "\",\"bad\":" + (isBad(r.reason) ? "true" : "false");
    if (r.ver[0] && strcmp(r.ver, FW_VERSION) != 0) j += ",\"ver\":\"" + String(r.ver) + "\"";
    if (r.at) j += ",\"at\":" + String(r.at);
    if (r.crash[0]) { String c = r.crash; c.replace("\\", "/"); c.replace("\"", "'"); j += ",\"crash\":\"" + c + "\""; }
    if (r.known) j += ",\"up\":" + String(r.upSec) + ",\"min\":" + String(r.minHeap) + ",\"block\":" + String(r.minBlock);
    j += "}";
  }
  return j + "]";
}

}  // namespace restarts
#endif
