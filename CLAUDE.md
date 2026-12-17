# Working on esp-webui-core

This repo is the one copy of the web UI, sign-in, network and update code shared by
several ESP32 projects (each holds it as a git submodule in `src/webui`).

- A change to shared behaviour or look is made here, never in a project's copy. If a
  project needs something different, add a setting (`webui_config.h`) or a hook
  (`webui.h`) rather than a fork of the page or function.
- Follow DESIGN.md; if a change needs a new rule, add the rule to DESIGN.md in the
  same change.
- Keep it venue-neutral: no church, venue or person names.
- Before pushing: `test/build.sh` must pass (ESP32 and ESP32-S3). For page changes,
  look at the pages at 390 px and desktop width.
- One branch and pull request per change; the owner merges. Projects then move their
  submodule to the new commit in their own pull request.
- ESP32 core 4.0.0 (`core-version.txt`). `NetworkClient`/`WiFiClient::setTimeout`
  takes milliseconds in this core.
