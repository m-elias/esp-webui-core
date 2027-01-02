# Working on esp-webui-core

This repo is the one copy of the web UI, sign-in, network and update code shared by
several ESP8266 projects (each holds it as a git submodule in `src/webui`).

- A change to shared behaviour or look is made here, never as a separate copy in a
  project. If a project needs something different, add a setting (`webui_config.h`)
  or a hook (`webui.h`) rather than a fork of the page or function.
- Follow DESIGN.md; if a change needs a new rule, add the rule to DESIGN.md in the
  same change.
- Keep it venue-neutral: no church, venue or person names.

## Which version this is

Three long-lived branches, kept apart on purpose (the owner's decision). Never merge
`esp8266` or `esp8266-plain` into `main`, and don't delete any of the three.

- `main`: ESP32 projects.
- `esp8266` (**this branch**): ESP8266 with the shared pages.
- `esp8266-plain`: ESP8266 with one plain page (`plain.h`) in place of the shared ones.

Fixes flow one way: merge `main` into `esp8266`, then `esp8266` into `esp8266-plain`. A fix
made here that the ESP32 needs too is made again on `main` by hand. The ESP32 parts are left
in the shared files (behind `WEBUI_ESP8266`) only so those merges stay small: this branch
isn't built or used for the ESP32.

## How core changes are made here

- Work from the project's `src/webui` folder, a full checkout of this repo. Each project's
  submodule pointer is the core version tested on its device; move it only after a test
  build has run there.
- Check whether the project's core is behind: `git -C src/webui fetch -q origin esp8266 &&
  git -C src/webui log --oneline HEAD..origin/esp8266`.
- `test/build.sh` must pass (ESP8266; CI runs it on every push), then commit,
  `git pull --rebase origin esp8266` and push to `esp8266`.

- ESP32 core 4.0.0 (`core-version.txt`). `NetworkClient`/`WiFiClient::setTimeout`
  takes milliseconds in this core.
- Web sockets (ESPAsyncWebServer): the server calls a web socket's event handler while
  holding its own client-list lock. So never call the web socket (`ws.client`, `text`,
  `close`, `textAll`) while holding a lock of yours that the event handler also takes:
  copy what you need under your lock, release it, then call the web socket (by client
  id). `close()` can run the disconnect event straight away in your own task, so a
  plain (non-recursive) mutex held around it deadlocks that task, and async_tcp then
  waits on the list lock: that hung the soundboard (task watchdog on async_tcp).
