# esp-webui-core (ESP8266 version)

The shared web interface and networking, for ESP8266 projects. There are three versions, each
a branch kept on purpose, never merged into one:

| Branch | For |
| --- | --- |
| [`main`](https://github.com/m-elias/esp-webui-core/tree/main) | ESP32 |
| [`esp8266`](https://github.com/m-elias/esp-webui-core/tree/esp8266) (this one) | ESP8266, with the shared pages |
| [`esp8266-plain`](https://github.com/m-elias/esp-webui-core/tree/esp8266-plain) | ESP8266, with one plain page that uses far less memory |

Every project that uses it gets the same look, the same sign-in, and the same fixes:

- **Network**: Wi-Fi that always joins the strongest access point of a network (and
  moves to a stronger one), an optional backup network (used when the main one
  can't be joined, left again once the main one is back), a setup hotspot named after the MAC with a captive
  "sign in to network" page, `<name>.local` names, wired Ethernet first where
  the board has it (Wi-Fi takes over while the cable is out), and an optional fixed IP
  address per network and for Ethernet (the gateway may be blank; checked for clashes before it's saved,
  with a fall-back to automatic if the gateway doesn't answer).
- **Sign-in**: first-run admin password, sign-in page, Show on every password field,
  sessions kept across restarts (30 days unused), lock-out after wrong passwords,
  optional other accounts (see `accounts.h`), recovery button.
- **Updates**: firmware upload with progress, automatic rollback if the new version
  doesn't start, switch back to the previous version, backup and restore.
- **Pinned tiles**: any info tile on the Network and Update pages can be pinned as a chip under
  the tabs. The "In use" chip shows the connection: Ethernet, or Wi-Fi with its network and signal.
- **Look**: dark touch-friendly styles, tab bar, accent colour, browser tabs titled
  `<page> - <device name>`, a "lost contact" banner, the shared Settings cards.

Layout and wording rules: [DESIGN.md](DESIGN.md).

## Using it in a project

The library lives in the sketch's `src/webui` folder as a git submodule, so the
Arduino IDE and arduino-cli build it with the sketch:

```sh
git submodule add -b esp8266 https://github.com/m-elias/esp-webui-core firmware/<sketch>/src/webui
```

Beside the `.ino`, the project keeps:

**`app_config.h`**

| Setting | What it is |
| --- | --- |
| `APP_NAME` | Page titles and headings |
| `APP_BANNER` | Serial start-up banner |
| `APP_HOSTNAME` | Default `<name>.local` (`WEBUI_HOSTNAME_MAC 1` adds the end of the MAC) |
| `APP_HOTSPOT_PREFIX` | Setup hotspot name, + the last 4 hex digits of the MAC |
| `APP_FW_MARKER` | Text every firmware image carries; uploads without it are refused |
| `APP_COOKIE` | Sign-in cookie name |
| `WEBUI_TABS` | The tab bar: `"[['/','Status','Status'],['/settings','Settings','Settings'],...]"` (path, label, short label on phones) |

Optional: `WEBUI_ACCENT` (default accent colour), `WEBUI_APP_NAMESPACES` (the
project's Preferences namespaces, erased by a factory reset), `WEBUI_HEAD_EXTRA`
(home-screen icons, manifest), `WEBUI_EXTRA_TITLES`, `WEBUI_BACKUP_WHAT`,
`WEBUI_BACKUP_FORMAT`, `WEBUI_UPDATE_CARDS`, `WEBUI_RESTORE_PREP_JS`, `WEBUI_RESTORE_APP_JS`, `WEBUI_ADMIN_LABEL`,
`WEBUI_ACCOUNT_FORGOT`, `WEBUI_SIGNIN_BY_PASSWORD` (1 = no name list; the password decides the
account), `WEBUI_SIGNIN_HINT`, `WEBUI_USER_PASSWORD` (0 hides other accounts' Password link),
`WEBUI_MAX_SENDING` (larger answers sent at once; the rest wait their turn), `WEBUI_HOTSPOT_11G`
(ESP8266 hotspot in 802.11g), `WEBUI_HOTSPOT_AFTER_MS` (how long Wi-Fi is missing before the
hotspot opens), `WEBUI_HOTSPOT_JOIN_MS` (the same for a network not joined yet), `WEBUI_HOTSPOT_PASS` or the `appHotspotPassword()` hook (WPA2), `WEBUI_DEFAULT_SSID` /
`WEBUI_DEFAULT_PASS` (a built-in network). Defaults and details: `webui_config.h`.

**`board.h`**: `BOARD_NAME`, `BUTTON_PIN` (-1 = none) and `WEBUI_BUTTON_NAME`
(e.g. `"BOOT"`), and for wired Ethernet the `ETH_PHY_*` pins (see the soundboard's
`board.h` for a LAN8720 board, the DMX Deck XL's for an IP101 on an ESP32-P4).

**ESP32-P4 boards** have no Wi-Fi of their own: it runs on a second chip (ESP32-C6)
over SDIO, set up by the Arduino core. Crash records list the code addresses found
on the stack instead of a list of callers.

**The sketch**

```cpp
#include "src/webui/webui.h"
#include "src/webui/pages.h"

void setup() {
  // ... the project's own begin()s
  webui::begin();                                   // updates, sign-in, network
  webui::server().on("/", HTTP_GET, [](AsyncWebServerRequest *r) { webui::sendPage(r, STATUS_PAGE); });
  // ... the project's other routes
  webui::start();                                   // the shared routes, then the server
}

void loop() {
  webui::loop();
  // ...
}
```

**The loop on the ESP8266:** end `loop()` with `delay(20)`, not `delay(1)` or `delay(2)`. Waking
every 2 ms made the radio lose the access point's slow (1 Mbps) frames: networks that use those rates
weren't heard, or dropped every 15 s or so, while networks without them worked.

Project pages start with `PAGE_HEAD("<Page> - " APP_NAME)` and a `<div id="msg"
class="status"></div>`. A Settings page places the shared cards:
`WEBUI_CARD_ACCENT`, `WEBUI_CARD_THIS_DEVICE`, `WEBUI_CARD_SIGNED_IN`,
`WEBUI_CARD_ADMIN_PASSWORD`, `WEBUI_CARD_DEVICE(", the mixer settings")`,
`WEBUI_RECOVERY_INFO`. See `examples/minimal`.

**Hooks** (all optional; define them in the project, in `namespace webui`):
`appNeed(url)` who may open the project's own URLs (default: admin only),
`appStatus(json)` extra `/api/status` fields, `appMe(json, who)` extra `/api/me`
fields, `appBackup(json, secrets)` the project's part of the backup (or `appBackupPiece(i, out, secrets)`,
a piece at a time, for a large one),
`appSignedOut(user)` close open live connections on a sign-out,
`appUpdating(on)` a firmware upload started or failed part-way (blank a PSRAM-fed screen while it runs),
`appBeforeRestart()` just before any restart the library does (e.g. latch an output
pin so it doesn't glitch).

**Icons** (optional): define `webui::appIcons()` returning the project's PNGs
(`tab32`, `tab48`, `home180`, `home192`, `home512`; leave any out). Without them
there's no icon and nothing breaks. `WEBUI_HOMESCREEN 0` turns off the home-screen
links; `WEBUI_SHORT_NAME` is the name under the home-screen icon. The
`WEBUI_CARD_ICON` card lets the admin upload a picture (needs a LittleFS partition).
Rules: DESIGN.md.

**Other accounts**: implement the functions in `accounts.h` (the soundboard's
musicians do); without them only the admin can sign in.

**Sign-in by approval** (optional): `WEBUI_APPROVAL 1` adds a "No password?" card to
the sign-in page. The project shows that a request is waiting
(`auth::approvalPending()`, e.g. a flashing key) and approves it with
`auth::approve("with the X key")`; a short press of the recovery button approves too.
The browser is signed in to account `WEBUI_APPROVAL_ACCOUNT` (default 0; the project's
`accounts.h` functions must accept it). Wording: `WEBUI_APPROVAL_TEXT`,
`WEBUI_APPROVAL_WAITING`.

## Shared URLs

Pages: `/login`, `/setup`, `/network`, `/update`. Icons: `/favicon.ico`,
`/tab-32.png`, `/tab-48.png`, `/icon-180.png`, `/icon-192.png`, `/icon-512.png`,
`/icon-512.jpg`, `/manifest.json`. Scripts and styles:
`/touch.css`, `/theme.css`, `/webui.js`, `/nav.js`, `/restore.js`.
APIs: `/api/status`, `/api/me`, `/api/login`, `/api/login/names`, `/api/login/approve`, `/api/logout`,
`/api/setup`, `/api/setup/restore`, `/api/scan`, `/api/wifi`, `/api/hostname`,
`/api/forget`, `/api/ip`, `/api/restart`, `/api/fw`, `/api/fw/upload`, `/api/fw/rollback`, `/api/fw/log`, `/api/fw/coredump`,
`/api/backup`, `/api/restore/secrets`, `/api/settings/ui`, `/api/settings/icon`,
`/api/settings/icon/default`, `/api/users/admin`,
`/api/users/signoutall`, `/api/users/factoryreset`.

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

## Not yet

- `styles.h` still carries the soundboard's fader and musician styles; they move to
  the soundboard once each can be checked on screen.

## Licence

GPL-3.0-or-later. The styles are adapted from TouchFriendlyStyles.h in
Firmware_Teensy_AiO-New-Dawn (AOG Group, GPL v3 or later).
