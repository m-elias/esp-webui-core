#!/usr/bin/env bash
# Builds the example for each board, with the library copied in as src/webui (the way
# a project holds it). Usage: test/build.sh [fqbn ...]
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
# gzipped copies of touch.css / webui.js / restore.js. The check compares the exact compressed
# bytes, which depend on the zlib version, so it can fail on a runner whose zlib differs from the one
# that made the file (WEBUI_SKIP_GZ_CHECK=1 in CI: the device re-checks each copy against its source anyway).
if [ -z "${WEBUI_SKIP_GZ_CHECK:-}" ]; then python3 "$here/tools/gzip_assets.py" --check; fi
boards=("$@")
[ ${#boards[@]} -gt 0 ] || boards=("esp8266:esp8266:nodemcuv2:eesz=4M2M")   # 4 MB, 2 MB of it for files
for ex in "$here"/examples/*/; do
  name=$(basename "$ex")
  work=$(mktemp -d)/$name
  mkdir -p "$work/src/webui"
  cp "$ex"* "$work/"
  find "$here" -maxdepth 1 -type f \( -name '*.h' -o -name '*.cpp' \) -exec cp {} "$work/src/webui/" \;
  for b in "${boards[@]}"; do
    echo "== $name on $b"
    log=$(mktemp)
    case "$b" in
      esp8266:*) extra=() ;;                                  # one app area; the layout is in the board options
      *)         extra=(--build-property "build.partitions=min_spiffs" --build-property "upload.maximum_size=1966080"
                        --build-property "compiler.c.elf.extra_flags=-Wl,--wrap=esp_wifi_init" --build-property "compiler.cpp.extra_flags=-DWEBUI_WRAP_WIFI_INIT") ;;
    esac
    out=$(mktemp -d)
    if arduino-cli compile -b "$b" ${extra[@]+"${extra[@]}"} --output-dir "$out" "$work" >"$log" 2>&1; then
      { grep -E "Sketch uses|Global variables" "$log" || tail -8 "$log"; }
      # The Update page refuses a .bin without "<APP_FW_MARKER>=": make sure the linker kept it.
      marker=$(sed -n 's/^#define APP_FW_MARKER *"\([^"]*\)".*/\1/p' "$work/app_config.h")
      if [ -n "$marker" ] && ! LC_ALL=C grep -aqF "$marker=" "$out/$name.ino.bin"; then
        echo "FAILED: $name on $b: the firmware has no \"$marker=\" version marker (the Update page would refuse it)"; exit 1
      fi
    else
      { grep -E "error|Error" "$log" | head -40 || true; }; echo "FAILED: $name on $b"; tail -15 "$log"; exit 1
    fi
  done
done
echo "all builds passed"
