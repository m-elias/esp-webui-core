# esp-webui-core (ESP8266 plain version)

Networking, sign-in and updates for small ESP8266 projects, with one plain web page. There are
three versions, each a branch kept on purpose, never merged into one:

| Branch | For |
| --- | --- |
| [`main`](https://github.com/m-elias/esp-webui-core/tree/main) | ESP32 |
| [`esp8266`](https://github.com/m-elias/esp-webui-core/tree/esp8266) | ESP8266, with the shared pages |
| [`esp8266-plain`](https://github.com/m-elias/esp-webui-core/tree/esp8266-plain) (this one) | ESP8266, with one plain page that uses far less memory |

- **Network**: joins the strongest access point and moves to a stronger one, an optional built-in
  network, a setup hotspot with a "sign in to network" page, `<name>.local`.
- **Sign-in**: an admin password set on the first visit, lock-out after wrong ones, recovery button.
- **Updates**: firmware upload with progress. There is no rollback on an ESP8266.
- **Log and restart record**, also on the serial port.
- **The page**: status, the log, firmware upload, name and Wi-Fi. One request per page load, and
  its server is removed when it isn't needed, so its memory is free for the device's own work.

Page rules: [DESIGN.md](DESIGN.md).

## Using it in a project

The library lives in the sketch's `src/webui` folder as a git submodule:

```sh
git submodule add -b esp8266-plain https://github.com/m-elias/esp-webui-core firmware/<sketch>/src/webui
```

Beside the `.ino`, the project keeps `app_config.h` and `board.h` (see `examples/minimal`):

| Setting | What it is |
| --- | --- |
| `APP_NAME` | Browser tab title |
| `APP_HOSTNAME` | Default `<name>.local` (`WEBUI_HOSTNAME_MAC 1` adds the end of the MAC) |
| `APP_HOTSPOT_PREFIX` | Setup hotspot name, + the last 4 hex digits of the MAC |
| `APP_FW_MARKER` | Text every firmware image carries; uploads without it are refused |
| `APP_COOKIE` | Sign-in cookie name |
| `BOARD_NAME`, `BUTTON_PIN`, `WEBUI_BUTTON_NAME` | The board and its recovery button (-1 = none) |

Optional settings, with their defaults, are in `webui_config.h`: the built-in network, the
hotspot's delay and password, log lines, and how long the page stays on.

```cpp
void setup() {
  // ... the project's own start-up; outputs first
  webui::begin();          // restart record, updates, sign-in, network
  plain::begin();          // the page
}

void loop() {
  webui::loop();
  // ...
  delay(20);
}
```

**End `loop()` with `delay(20)`**, not `delay(1)` or `delay(2)`. Waking every 2 ms made the radio
lose the access point's slow (1 Mbps) frames: networks that use those rates weren't heard, or
dropped every 15 s or so, while networks without them worked.

**The page's hooks** (`plain.h`, all optional, in `namespace plain`): `appTitle()`, `appRows(html)`
more Status lines, `appSection(i, html)` the project's own sections, `appRoutes(server)` their
routes, `appWanted()` a reason to keep the page on, `appPage(on)` it was turned on or off.
`plain::ask(true)` turns the page on, e.g. from an MQTT message.

**Other hooks** (`webui.h`): `appHostnameFixed()`, `appHotspotPassword()`, `appBeforeRestart()`,
`appNote(line)`.

The network code also knows a backup network and fixed addresses (`net.h`), but the page has no
fields for them; a project that needs them calls them from a section of its own.

## Building and testing

ESP8266 core 3.1.2 (`core-version-esp8266.txt`) and the libraries in `libraries-esp8266.txt`.
`test/build.sh` builds each example for a 4 MB ESP8266 with the library copied in as
`src/webui`; GitHub runs it on every push.

**1 MB boards** (Sonoff POW, ESP-01): a firmware and its update don't both fit, so the update is
uploaded compressed and the boot loader unpacks it. After the build:

```sh
python3 src/webui/tools/pack_ota.py firmware.ino.bin firmware-ota.bin "<APP_FW_MARKER>=<version>"
```

It fails if the board wouldn't have room for the next update. The first flash, by USB, uses the
plain `.bin`. There is no rollback on an ESP8266.

## Licence

GPL-3.0-or-later.
