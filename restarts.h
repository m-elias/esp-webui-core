// Restart record: why the device last restarted, how long it had been running, and how
// low its free memory got before that. Kept across restarts (the last 5) so a crash or
// hang that happened while nobody was watching still shows on the Update page.
#pragma once
#include <Arduino.h>

namespace restarts {

void begin();                  // once, first thing in webui::begin()
void loop();                   // keeps the running figures in memory that survives a restart
void because(const char *why); // say why, just before a planned restart ("update", ...)
String json();
bool dump(size_t &addr, size_t &size);   // the last full crash report in flash (core dump)                 // "heap":{...},"restarts":[...] (no braces)

}  // namespace restarts
