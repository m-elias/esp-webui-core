#include "restarts.h"
#if !defined(ESP8266)
#include "devlog.h"
#include "webui.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <esp_attr.h>
#include <esp_sntp.h>
#include <esp_app_desc.h>
#include <esp_core_dump.h>
#include <esp_memory_utils.h>
#include <esp_flash.h>
#include <esp_crc.h>
#include <time.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

namespace restarts {

// Memory that keeps its contents through a crash, watchdog or software restart (not a
// power cut). The check value tells a real record from power-on garbage.
struct Rtc {
  uint32_t magic;
  uint32_t upSec;      // running time at the last update
  uint32_t minHeap;    // lowest free memory seen
  uint32_t minBlock;   // smallest "largest free block" seen (fragmentation)
  char     why[16];    // planned restart: what asked for it
  uint32_t epoch;      // the time (Unix seconds) at the last update, 0 = clock not set
  char     ver[16];    // the firmware version that is running
  char     lowAt[40];  // what was being answered when free memory was lowest
  uint32_t check;
};
static RTC_NOINIT_ATTR Rtc s_rtc;
static const uint32_t MAGIC = 0x57554952;   // "WUIR"

struct Rec {             // one restart, as saved
  uint8_t  reason;       // esp_reset_reason_t
  uint8_t  known;        // the figures before it are known
  char     why[16];
  uint32_t upSec, minHeap, minBlock;
  uint32_t at;           // when it happened (Unix seconds), 0 = not known
  char     crash[200];   // crash report: reason, task, address list (read with the build's .elf)
  char     ver[16];      // firmware that was running when it happened ("" = not known)
  char     lowAt[40];    // what was being answered when free memory was lowest ("" = nothing)
};
static const int KEEP = 5;
static Rec s_recs[KEEP];
static int s_n = 0;
static uint32_t s_lastMs = 0;
static bool s_atDone = false;          // the newest restart's time is filled in (or known)
static bool s_sntpChecked = false;
static const char *KEY = "recs5";      // "recs" … "recs4" were older layouts
static const uint32_t CLOCK_OK = 1700000000;   // before this, the clock isn't set yet

static void save() {
  Preferences p;
  p.begin("wuirst", false);
  p.putBytes(KEY, s_recs, sizeof(Rec) * s_n);
  p.end();
}

static uint32_t sum(const Rtc &r) {
  const uint8_t *p = (const uint8_t *)&r;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(Rtc, check); i++) h = (h ^ p[i]) * 16777619u;
  return h;
}
static bool rtcValid() { return s_rtc.magic == MAGIC && s_rtc.check == sum(s_rtc); }
// The record is written from the main loop (once a second) and from the web server's
// task (because(): Update, Restart button…). Each change and its check value are made
// under this lock, so one can't catch the other half-way and wipe the record (a planned
// restart then showed as "Restarted by the firmware", with no figures).
static portMUX_TYPE s_rtcMux = portMUX_INITIALIZER_UNLOCKED;

static void rtcStart() {
  memset(&s_rtc, 0, sizeof s_rtc);
  s_rtc.magic = MAGIC;
  s_rtc.minHeap = s_rtc.minBlock = 0xFFFFFFFF;
  strlcpy(s_rtc.ver, FW_VERSION, sizeof s_rtc.ver);
  s_rtc.check = sum(s_rtc);
}

static bool isBad(uint8_t r) {   // a crash, hang or power dip, as opposed to a planned restart
  return r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT ||
         r == ESP_RST_WDT || r == ESP_RST_BROWNOUT;
}

static const char *reasonText(uint8_t r, const char *why) {
  switch (r) {
    case ESP_RST_POWERON:  return "Power on";
    case ESP_RST_EXT:      return "Reset pin";
    case ESP_RST_SW:       return why[0] ? why : "Restarted by the firmware";
    case ESP_RST_PANIC:    return "Crashed";
    case ESP_RST_INT_WDT:  return "Hung (interrupt watchdog)";
    case ESP_RST_TASK_WDT: return "Hung (task watchdog)";
    case ESP_RST_WDT:      return "Hung (watchdog)";
    case ESP_RST_DEEPSLEEP:return "Woke from sleep";
    case ESP_RST_BROWNOUT: return "Power dipped (brownout)";
    case ESP_RST_SDIO:     return "SDIO reset";
    default:               return "Other";
  }
}

// The firmware saves a crash report (core dump) to flash when it crashes. Keep the
// short form of it with this restart, then clear it so it is only reported once.
static void readCrash(Rec &r) {
  size_t addr = 0, size = 0;
  if (esp_core_dump_image_check() != ESP_OK || esp_core_dump_image_get(&addr, &size) != ESP_OK) return;
  // The full report stays in flash (for /api/fw/coredump) until the next crash
  // replaces it; remember which one this is so it is added to the record only once.
  uint8_t head[32] = {};
  esp_flash_read(NULL, head, addr, sizeof head);
  char id[24];
  snprintf(id, sizeof id, "%u-%08lx", (unsigned)size, (unsigned long)esp_crc32_le(0, head, sizeof head));
  Preferences p;
  p.begin("wuirst", false);
  const bool seen = p.getString("dump", "") == id;
  if (!seen) p.putString("dump", id);
  p.end();
  if (seen) return;
  esp_core_dump_summary_t *sm = (esp_core_dump_summary_t *)calloc(1, sizeof(esp_core_dump_summary_t));
  if (sm && esp_core_dump_get_summary(sm) == ESP_OK) {
    char reason[256] = "";
    esp_core_dump_get_panic_reason(reason, sizeof reason);
    String why = reason[0] ? reason : "crash";
    why.replace("Task watchdog got triggered. The following tasks/users did not reset the watchdog in time:", "Task watchdog:");
    why.replace("\n", " "); why.replace("\r", ""); why.replace(" - ", " "); why.trim();
    String c = why + " | task " + String(sm->exc_task) + " | ";
    char a[12];
    snprintf(a, sizeof a, "0x%08lx", (unsigned long)sm->exc_pc);
    c += a;
#if CONFIG_IDF_TARGET_ARCH_XTENSA
    for (uint32_t i = 0; i < sm->exc_bt_info.depth && i < 16; i++) {
      if (c.length() > sizeof(r.crash) - 13) break;
      snprintf(a, sizeof a, " 0x%08lx", (unsigned long)sm->exc_bt_info.bt[i]);
      c += a;
    }
    if (sm->exc_bt_info.corrupted) c += " (cut)";
#else
    // RISC-V chips (P4, C3, ...) save no list of callers: the return address, then every
    // code address found on the saved stack ("stack:"). Some of those are left over from
    // earlier calls, so read them as possible callers.
    snprintf(a, sizeof a, " 0x%08lx", (unsigned long)sm->ex_info.ra);
    c += a;
    c += " stack:";
    const uint32_t *w = (const uint32_t *)sm->exc_bt_info.stackdump;
    const uint32_t n = min((uint32_t)sizeof(sm->exc_bt_info.stackdump), sm->exc_bt_info.dump_size) / 4;
    for (uint32_t i = 0; i < n && c.length() <= sizeof(r.crash) - 13; i++) {
      if (!esp_ptr_executable((const void *)w[i])) continue;
      snprintf(a, sizeof a, " 0x%08lx", (unsigned long)w[i]);
      c += a;
    }
#endif
    strlcpy(r.crash, c.c_str(), sizeof r.crash);
    devlog::add("crash report", r.crash);
  }
  free(sm);
}

bool dump(size_t &addr, size_t &size) {
  return esp_core_dump_image_check() == ESP_OK && esp_core_dump_image_get(&addr, &size) == ESP_OK;
}

void begin() {
  const uint8_t reason = (uint8_t)esp_reset_reason();
  Rec now = {};
  now.reason = reason;
  // The plain ESP32 often reports a power-up as a watchdog reset (RTCWDT_RTC_RESET),
  // e.g. when it's plugged back in. A real hang keeps the RTC notes of the run before;
  // a power-up has none. So a "watchdog" with no notes was the power coming on.
  if (reason == ESP_RST_WDT && !rtcValid()) {
    now.reason = ESP_RST_POWERON;
    devlog::add("restart", "power on (the chip reported it as a watchdog reset)");
  }
  if (now.reason != ESP_RST_POWERON && reason != ESP_RST_BROWNOUT && rtcValid()) {
    now.known = 1;
    now.upSec = s_rtc.upSec;
    now.minHeap = s_rtc.minHeap;
    now.minBlock = s_rtc.minBlock;
    memcpy(now.lowAt, s_rtc.lowAt, sizeof now.lowAt - 1);
    if (reason == ESP_RST_SW) memcpy(now.why, s_rtc.why, sizeof now.why - 1);
    // A planned restart (update, restart button…) that the chip finished with its
    // watchdog reset instead of a clean one (the S3 can, with its screen running): still
    // the planned restart, not a hang.
    else if (reason == ESP_RST_WDT && s_rtc.why[0]) {
      now.reason = ESP_RST_SW;
      memcpy(now.why, s_rtc.why, sizeof now.why - 1);
      devlog::add("restart", "planned restart finished by the watchdog reset");
    }
    memcpy(now.ver, s_rtc.ver, sizeof now.ver - 1);
  }
  if (rtcValid() && s_rtc.epoch >= CLOCK_OK) now.at = s_rtc.epoch;   // last second the old run knew the time
  s_atDone = now.at != 0;
  readCrash(now);
  Preferences p;
  p.begin("wuirst", false);
  if (p.isKey("recs")) p.remove("recs");
  if (p.isKey("recs2")) p.remove("recs2");
  if (p.isKey("recs3")) p.remove("recs3");
  if (p.isKey("recs4")) p.remove("recs4");
  s_n = p.getBytes(KEY, s_recs, sizeof s_recs) / sizeof(Rec);
  if (s_n > KEEP) s_n = KEEP;
  // A new firmware starts a new history: only the restart into it is kept.
  char build[17];
  esp_app_get_elf_sha256(build, sizeof build);
  // A new firmware starts a new history: ordinary restarts are dropped, crashes and
  // hangs are kept (marked with the firmware they happened on) so one just before an
  // update isn't lost.
  if (p.getString("build", "") != build) {
    int k = 0;
    for (int i = 0; i < s_n; i++) if (isBad(s_recs[i].reason)) s_recs[k++] = s_recs[i];
    s_n = k;
    p.putString("build", build);
  }
  memmove(&s_recs[1], &s_recs[0], sizeof(Rec) * (KEEP - 1));
  s_recs[0] = now;
  if (s_n < KEEP) s_n++;
  p.end();
  save();
  { char b[144];
    if (now.known) snprintf(b, sizeof b, "%s after %lu s, lowest free memory %lu KB, %s%s", reasonText(now.reason, now.why),
                            (unsigned long)now.upSec, (unsigned long)(now.minHeap / 1024),
                            now.lowAt[0] ? "during " : "between requests", now.lowAt);
    else snprintf(b, sizeof b, "%s", reasonText(now.reason, now.why));
    devlog::add("restart", b); }
  rtcStart();
}

void loop() {
  if (millis() - s_lastMs < 1000) return;
  s_lastMs = millis();
  const uint32_t up = (uint32_t)(esp_timer_get_time() / 1000000);
  const uint32_t mh = heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  const uint32_t lb = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
  // What the web server was answering around a new low (a page load is several
  // requests; the oldest is kept). Checked once a second, so a short dip may show the
  // requests just after it; "" = none, e.g. Wi-Fi traffic between requests. Read
  // before taking the lock (it takes its own).
  String w;
  if (mh < s_rtc.minHeap) {
    w = webui::requestsNow();
    const int cut = w.indexOf(" (");
    if (cut >= 0) w.remove(cut);
  }
  portENTER_CRITICAL(&s_rtcMux);
  if (!rtcValid()) rtcStart();
  s_rtc.upSec = up;
  if (mh < s_rtc.minHeap) { s_rtc.minHeap = mh; strlcpy(s_rtc.lowAt, w.c_str(), sizeof s_rtc.lowAt); }
  if (lb < s_rtc.minBlock) s_rtc.minBlock = lb;
  s_rtc.check = sum(s_rtc);
  portEXIT_CRITICAL(&s_rtcMux);

  // The time, for the record. Devices that don't set their clock themselves get it
  // from the internet here (UTC; pages show it in the browser's own time zone).
  if (!s_sntpChecked && millis() > 5000) {
    s_sntpChecked = true;
    if (!esp_sntp_enabled()) {
      // configTime() also sets the time zone to UTC; put back the project's own zone.
      const char *tz = getenv("TZ");
      const String keep = tz ? tz : "";
      configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
      if (keep.length()) { setenv("TZ", keep.c_str(), 1); tzset(); }
    }
  }
  const time_t t = time(nullptr);
  if (t >= CLOCK_OK) {
    portENTER_CRITICAL(&s_rtcMux);
    s_rtc.epoch = (uint32_t)t;
    s_rtc.check = sum(s_rtc);
    portEXIT_CRITICAL(&s_rtcMux);
    if (!s_atDone) {             // the restart happened about when this run started
      s_atDone = true;
      s_recs[0].at = (uint32_t)t - s_rtc.upSec;
      save();
    }
  }
}

void because(const char *why) {
  portENTER_CRITICAL(&s_rtcMux);
  if (!rtcValid()) rtcStart();
  strlcpy(s_rtc.why, why, sizeof s_rtc.why);
  s_rtc.check = sum(s_rtc);
  portEXIT_CRITICAL(&s_rtcMux);
}

String json() {
  String j = "\"heap\":{\"free\":" + String(heap_caps_get_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL)) +
             ",\"min\":" + String(heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL)) +
             ",\"block\":" + String(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL)) + "},";
  size_t da, ds;
  if (dump(da, ds)) j += "\"coredump\":" + String((unsigned)ds) + ",";
  j += "\"restarts\":[";
  for (int i = 0; i < s_n; i++) {
    const Rec &r = s_recs[i];
    if (i) j += ",";
    j += "{\"why\":\"" + String(reasonText(r.reason, r.why)) + "\",\"bad\":";
    j += isBad(r.reason) ? "true" : "false";
    if (r.ver[0] && strcmp(r.ver, FW_VERSION) != 0) j += ",\"ver\":\"" + String(r.ver) + "\"";
    if (r.at) j += ",\"at\":" + String(r.at);
    if (r.crash[0]) {
      String c = r.crash; c.replace("\\", "/"); c.replace("\"", "'");
      j += ",\"crash\":\"" + c + "\"";
    }
    if (r.known) {
      j += ",\"up\":" + String(r.upSec) + ",\"min\":" + String(r.minHeap) + ",\"block\":" + String(r.minBlock);
      String w = r.lowAt; w.replace("\\", "/"); w.replace("\"", "'");
      j += ",\"lowAt\":\"" + w + "\"";
    }
    j += "}";
  }
  j += "]";
  return j;
}

}  // namespace restarts
#endif   // !ESP8266
