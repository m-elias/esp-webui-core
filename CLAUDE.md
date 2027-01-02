# Working on esp-webui-core

This repo is the one copy of the web UI, sign-in, network and update code shared by
several ESP32 projects (each holds it as a git submodule in `src/webui`).

- A change to shared behaviour or look is made here, never as a separate copy in a
  project. If a project needs something different, add a setting (`webui_config.h`)
  or a hook (`webui.h`) rather than a fork of the page or function.
- Follow DESIGN.md; if a change needs a new rule, add the rule to DESIGN.md in the
  same change.
- Keep it venue-neutral: no church, venue or person names.

## How core changes are made (no separate core chat, no branches or pull requests)

- `main` here is always the latest core. No project ever holds a newer one.
- Each project's submodule pointer (`src/webui`) is the core version tested on that
  device. A project only moves it after a test build has run on its device, so a
  core change that breaks one project never reaches it until it's fixed.
- Work on the core from the chat of whichever project you're focused on: its
  `src/webui` folder is a full checkout of this repo. Edit there, build that project.
- At the start of a project chat, check whether its core is behind:
  `git -C src/webui fetch -q origin main && git -C src/webui log --oneline HEAD..origin/main`.
  If anything is listed, say how many changes and offer to update first
  (`git -C src/webui checkout origin/main`, test build, then commit the new pointer
  once it has run on the device). Never make core changes on an old core.
- To push a core change: `test/build.sh` must pass (ESP32 and ESP32-S3; for page
  changes also look at 390 px and desktop width). Then in `src/webui`: commit,
  `git pull --rebase origin main`, push to `main`. Commit the project's new pointer
  only after the device test.
- Other projects pick up core changes on their own schedule with the check above.
- Exception: two more long-lived branches, kept apart from `main` on purpose (the owner's
  decision): `esp8266` (ESP8266 with the shared pages) and `esp8266-plain` (ESP8266 with one
  plain page). Never merge them into `main` or delete them. Fixes flow one way: merge `main`
  into `esp8266`, then `esp8266` into `esp8266-plain`, from time to time so they don't drift
  apart. A fix made there that the ESP32 needs too is made again here by hand.

- ESP32 core 4.0.0 (`core-version.txt`). `NetworkClient`/`WiFiClient::setTimeout`
  takes milliseconds in this core.
- Web sockets (ESPAsyncWebServer): the server calls a web socket's event handler while
  holding its own client-list lock. So never call the web socket (`ws.client`, `text`,
  `close`, `textAll`) while holding a lock of yours that the event handler also takes:
  copy what you need under your lock, release it, then call the web socket (by client
  id). `close()` can run the disconnect event straight away in your own task, so a
  plain (non-recursive) mutex held around it deadlocks that task, and async_tcp then
  waits on the list lock: that hung the soundboard (task watchdog on async_tcp).
