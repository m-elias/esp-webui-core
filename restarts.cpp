#include "restarts.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <esp_attr.h>

namespace restarts {

// Memory that keeps its contents through a crash, watchdog or software restart (not a
// power cut). The check value tells a real record from power-on garbage.
struct Rtc {
  uint32_t magic;
  uint32_t upSec;      // running time at the last update
  uint32_t minHeap;    // lowest free memory seen
  uint32_t minBlock;   // smallest "largest free block" seen (fragmentation)
  char     why[16];    // planned restart: what asked for it
  uint32_t check;
};
static RTC_NOINIT_ATTR Rtc s_rtc;
static const uint32_t MAGIC = 0x57554952;   // "WUIR"

struct Rec {             // one restart, as saved
  uint8_t  reason;       // esp_reset_reason_t
  uint8_t  known;        // the figures before it are known
  char     why[16];
  uint32_t upSec, minHeap, minBlock;
};
static const int KEEP = 5;
static Rec s_recs[KEEP];
static int s_n = 0;
static uint32_t s_lastMs = 0;

static uint32_t sum(const Rtc &r) {
  const uint8_t *p = (const uint8_t *)&r;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(Rtc, check); i++) h = (h ^ p[i]) * 16777619u;
  return h;
}
static bool rtcValid() { return s_rtc.magic == MAGIC && s_rtc.check == sum(s_rtc); }

static void rtcStart() {
  memset(&s_rtc, 0, sizeof s_rtc);
  s_rtc.magic = MAGIC;
  s_rtc.minHeap = s_rtc.minBlock = 0xFFFFFFFF;
  s_rtc.check = sum(s_rtc);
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

void begin() {
  const uint8_t reason = (uint8_t)esp_reset_reason();
  Rec now = {};
  now.reason = reason;
  if (reason != ESP_RST_POWERON && reason != ESP_RST_BROWNOUT && rtcValid()) {
    now.known = 1;
    now.upSec = s_rtc.upSec;
    now.minHeap = s_rtc.minHeap;
    now.minBlock = s_rtc.minBlock;
    if (reason == ESP_RST_SW) memcpy(now.why, s_rtc.why, sizeof now.why - 1);
  }
  Preferences p;
  p.begin("wuirst", false);
  s_n = p.getBytes("recs", s_recs, sizeof s_recs) / sizeof(Rec);
  if (s_n > KEEP) s_n = KEEP;
  memmove(&s_recs[1], &s_recs[0], sizeof(Rec) * (KEEP - 1));
  s_recs[0] = now;
  if (s_n < KEEP) s_n++;
  p.putBytes("recs", s_recs, sizeof(Rec) * s_n);
  p.end();
  Serial.printf("[%7.1fs] restart: %s", millis() / 1000.0, reasonText(now.reason, now.why));
  if (now.known) Serial.printf(" after %lu s, lowest free memory %lu bytes", (unsigned long)now.upSec, (unsigned long)now.minHeap);
  Serial.print("\r\n");
  rtcStart();
}

void loop() {
  if (millis() - s_lastMs < 1000) return;
  s_lastMs = millis();
  if (!rtcValid()) rtcStart();
  s_rtc.upSec = (uint32_t)(esp_timer_get_time() / 1000000);
  const uint32_t mh = heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT);
  const uint32_t lb = heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT);
  if (mh < s_rtc.minHeap) s_rtc.minHeap = mh;
  if (lb < s_rtc.minBlock) s_rtc.minBlock = lb;
  s_rtc.check = sum(s_rtc);
}

void because(const char *why) {
  if (!rtcValid()) rtcStart();
  strlcpy(s_rtc.why, why, sizeof s_rtc.why);
  s_rtc.check = sum(s_rtc);
}

String json() {
  String j = "\"heap\":{\"free\":" + String(heap_caps_get_free_size(MALLOC_CAP_DEFAULT)) +
             ",\"min\":" + String(heap_caps_get_minimum_free_size(MALLOC_CAP_DEFAULT)) +
             ",\"block\":" + String(heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT)) + "},";
  j += "\"restarts\":[";
  for (int i = 0; i < s_n; i++) {
    const Rec &r = s_recs[i];
    if (i) j += ",";
    j += "{\"why\":\"" + String(reasonText(r.reason, r.why)) + "\",\"bad\":";
    const bool bad = r.reason == ESP_RST_PANIC || r.reason == ESP_RST_INT_WDT || r.reason == ESP_RST_TASK_WDT ||
                     r.reason == ESP_RST_WDT || r.reason == ESP_RST_BROWNOUT;
    j += bad ? "true" : "false";
    if (r.known) j += ",\"up\":" + String(r.upSec) + ",\"min\":" + String(r.minHeap) + ",\"block\":" + String(r.minBlock);
    j += "}";
  }
  j += "]";
  return j;
}

}  // namespace restarts
