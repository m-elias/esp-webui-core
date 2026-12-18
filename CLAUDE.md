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
- One branch and pull request per change, **into `next`**; the owner merges.
- `next` is the test branch: projects' test builds point their submodule at `next`
  and run on the bench devices. Once every change in it has been tried there, the
  owner merges `next` into `main` (a pull request from `next`). Only then do projects
  move their submodule to the new `main` commit, in their own pull request.
- A fix found while testing goes into `next` the same way (its own branch and PR).
- ESP32 core 4.0.0 (`core-version.txt`). `NetworkClient`/`WiFiClient::setTimeout`
  takes milliseconds in this core.
