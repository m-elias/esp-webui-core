#!/usr/bin/env python3
"""ESP8266: puts gzipped copies of every page of one build in the project's pages_gz.h.

With that file beside the .ino, the firmware carries the pages only compressed (about 100 KB
less flash), which is what lets it fit a 1 MB board with room for an update. Without it (a
build from the Arduino IDE) the pages are in as plain text and everything works the same.

The pages are taken as this build makes them, with the project's names, settings and version
in, so run it for each build with the same defines, and delete pages_gz.h afterwards:
    python3 src/webui/tools/gzip_pages.py <sketch folder> [-DNAME=value ...] web_pages.h:STATUS_PAGE,SETTINGS_PAGE
SPDX-License-Identifier: GPL-3.0-or-later
"""
import subprocess, sys, tempfile
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from gzip_assets import ICON, render

CORE = Path(__file__).resolve().parent.parent
SHARED = {"styles.h": ["TOUCH_CSS"],
          "pages.h": ["WEBUI_JS", "WEBUI_NAV_JS", "WEBUI_RESTORE_JS", "WEBUI_LOGIN_PAGE", "WEBUI_SETUP_PAGE",
                      "WEBUI_FIRMWARE_PAGE", "WEBUI_NETWORK_PAGE"]}


def main():
    sketch = Path(sys.argv[1]).resolve()
    defines = [a for a in sys.argv[2:] if a.startswith("-D")]
    files = [(CORE / f, names) for f, names in SHARED.items()]
    for a in sys.argv[2:]:
        if not a.startswith("-D"):
            f, names = a.split(":", 1)
            files.append((sketch / f, names.split(",")))
    target = sketch / "pages_gz.h"
    target.unlink(missing_ok=True)                       # never pack from a stale one
    names = [n for _, ns in files for n in ns]
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        (d / "Arduino.h").write_text("#pragma once\n#include <stddef.h>\n#include <stdint.h>\n#define PROGMEM\n")
        (d / "main.cpp").write_text(
            "#include <stdio.h>\n" + "".join(f'#include "{f}"\n' for f, _ in files) +
            "static void put(const char *dir, const char *name, const char *text) {\n"
            "  char p[600]; snprintf(p, sizeof p, \"%s/%s\", dir, name);\n"
            "  FILE *o = fopen(p, \"wb\"); fputs(text, o); fclose(o);\n}\n"
            "int main(int, char **v) {\n" + "".join(f'  put(v[1], "{n}.out", {n});\n' for n in names) + "}\n")
        subprocess.run(["g++", "-std=gnu++17", "-w", "-DESP8266", *defines, f"-I{d}", f"-I{sketch}",
                        str(d / "main.cpp"), "-o", str(d / "pack")], check=True)
        subprocess.run([str(d / "pack"), str(d)], check=True)
        items = [(n, (d / f"{n}.out").read_bytes()) for n in names]
    for n, src in items:
        if ICON in src:
            sys.exit(f"{n} has icon links (WEBUI_HOMESCREEN 1): packed pages can't carry the icon version")
    text = render(items, "this build's pages", "src/webui/webui.h").replace("gzip_assets.py", "gzip_pages.py", 1)
    target.write_text(text)
    print(f"packed {len(items)} pages: {sum(len(s) for _, s in items)} bytes of text")


main()
