#include "devlog.h"
#include "webui_config.h"
#include "webui.h"
#include <freertos/FreeRTOS.h>

namespace devlog {

static constexpr int LEN = 96;
#if WEBUI_LOG_LINES > 0
static char     s_text[WEBUI_LOG_LINES][LEN];
static uint32_t s_at[WEBUI_LOG_LINES];
static int      s_next = 0, s_count = 0;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;   // notes come from several tasks
#endif

bool on() { return WEBUI_LOG_LINES > 0; }

void add(const char *tag, const char *msg) {
  Serial.printf("[%7.1fs] %s: %s\r\n", millis() / 1000.0, tag, msg);
#if WEBUI_LOG_LINES == 0
  // No device log: the project's own log (appNote) gets every note instead.
  webui::appNote(String(tag) + ": " + msg);
#endif
#if WEBUI_LOG_LINES > 0
  char line[LEN];
  snprintf(line, sizeof line, "%s: %s", tag, msg);
  portENTER_CRITICAL(&s_mux);
  memcpy(s_text[s_next], line, LEN);
  s_at[s_next] = millis();
  s_next = (s_next + 1) % WEBUI_LOG_LINES;
  if (s_count < WEBUI_LOG_LINES) s_count++;
  portEXIT_CRITICAL(&s_mux);
#endif
}

String json() {
  String j = "[";
#if WEBUI_LOG_LINES > 0
  j.reserve(s_count * 80 + 4);
  for (int i = 0; i < s_count; i++) {
    const int k = (s_next - s_count + i + WEBUI_LOG_LINES) % WEBUI_LOG_LINES;
    char line[LEN]; uint32_t at;
    portENTER_CRITICAL(&s_mux);
    memcpy(line, s_text[k], LEN); at = s_at[k];
    portEXIT_CRITICAL(&s_mux);
    line[LEN - 1] = 0;
    String t = line; t.replace("\\", "/"); t.replace("\"", "'");
    if (i) j += ",";
    j += "[" + String(at / 1000) + ",\"" + t + "\"]";
  }
#endif
  return j + "]";
}

}  // namespace devlog
