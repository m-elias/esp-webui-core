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
- `esp8266`: ESP8266 with the shared pages.
- `esp8266-plain` (**this branch**): ESP8266 with one plain page (`plain.h`) in place of the shared ones.

Fixes flow one way: merge `main` into `esp8266`, then `esp8266` into `esp8266-plain`. A fix
made here that the ESP32 needs too is made again on `main` by hand. The ESP32 parts are left
in the shared files (behind `WEBUI_ESP8266`) only so those merges stay small: this branch
isn't built or used for the ESP32. A merge from `esp8266` will bring up the shared pages again
(`pages.h`, `styles.h`, `assets_gz.h`, `icons.cpp`) and the ESP32-only files: keep them deleted,
and take only what `plain.cpp`, `net.cpp`, `auth.cpp`, updates and the log need.

## How core changes are made here

- Work from the project's `src/webui` folder, a full checkout of this repo. Each project's
  submodule pointer is the core version tested on its device; move it only after a test
  build has run there.
- Check whether the project's core is behind: `git -C src/webui fetch -q origin esp8266-plain &&
  git -C src/webui log --oneline HEAD..origin/esp8266-plain`.
- `test/build.sh` must pass (ESP8266; CI runs it on every push), then commit,
  `git pull --rebase origin esp8266-plain` and push to `esp8266-plain`.

- ESP8266 core 3.1.2 (`core-version-esp8266.txt`).
