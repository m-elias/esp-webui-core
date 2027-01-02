# Design rules

Every project's pages follow these, so the projects look and behave the same and a
problem solved once stays solved. When a rule changes, change it here and in the
shared code, not in one project.

## Layout

- **Phone first.** Check every page at 390 px wide as well as on a desktop.
- **Cards.** Everything sits in a `.card` with a `WEBUI_H2` title.
- **No blank space.** A page's cards go in one `.cards` flow. /webui.js places them
  left to right, each into the shortest column, so they read across in page order and
  cards of different heights leave no gaps. A card keeps its column while the page is
  open (a card that grows only pushes down the ones below it); columns are worked out
  again only when the width changes or cards are added or removed. Columns are at least
  400 px wide: one on phones, two on laptops and tablets, three on screens 1400 px and
  wider. Use `.card-cols` (a row whose cards are stretched to the same
  height) only for a pair that is read side by side, like the main and backup networks.
- **Short cards.** A card is about a phone screen tall at most. A list of things the
  user adds (unmute times, ...) is one card per item, not one tall card, with the
  "Add ..." button in the card that introduces the list. Generated cards join the
  flow from a `display:contents` container.
- **Buttons.** A lone button sits centred under the card's content, sized to its
  label. Two buttons share a `.btn-row` only when both labels are short (about 14
  characters or less, e.g. "Save colour" / "Default"); otherwise each gets its own
  row, or the second action goes in its own card (Sign out is in "This device", not
  beside "Change admin password").
- **Button colours.** The main action is the accent colour (`touch-button`); others
  are grey (`secondary`); anything that erases or signs everyone out is red
  (`danger`) and asks for confirmation.
- **Read-only values** are `.status-item` rows, or `.tiles` for a group of short ones.
- **Pinnable tiles.** A tile in `.tiles` that is worth watching from other pages is
  `<div class="status-item" data-tile="key"></div>`, defined once in /webui.js
  (`wuiTiles`: label, source, how its value shows) and filled with
  `wuiTiles.fill(src, data)`. Tapping anywhere on the tile (except a link) pins or
  unpins it. Pinned tiles show as value-only chips under the tabs on every page, in the
  pages' order, so each chip keeps its place (admin, this browser only); tapping a chip unpins it. The
  chip's tooltip names it (`chip`, when the tile's label alone is unclear: "Ethernet address").
  The "In use" tile's chip covers the connection by itself: Ethernet, or Wi-Fi with the
  network it's on, "(backup)" and the signal. The address in use is its own tile.
- **Messages** float at the bottom of the screen (`msg()` in /webui.js, using the
  page's `#msg` box): green for done (goes after 4 s), red for a problem (stays until
  tapped). The page never scrolls or jumps to show one; pages don't define their own
  `msg()`.
- **Tabs.** Few enough to fit one row on a phone, with a short label for phones
  (`WEBUI_TABS`). Same order on every device: the device's own pages, then Users (if
  any), Network, Update, and Diagnostics (if any) last. Browser tabs read `<page> - <device name>`, set in the page head so
  the old name never shows.

## Forms

- **Save per part.** Each part that can be changed on its own (a card, or an item in
  a list) has its own Save button beside it (in a list: Save and Remove together).
  The Save button is greyed out until there is a change to save; then it shows in the
  accent colour with a thin light ring just inside its edge (an inset shadow:
  it takes no space, so nothing shifts). This is automatic (/webui.js) for every card whose
  button starts with "Save" (also "Upload" and "Change … password": greyed out until a
  file is picked or a password typed) (a change is any field, or which button of a `.seg` choice is on); a page that tracks it itself (lists of items) enables
  the button only when there's something to save and marks it `data-dirty="own"`,
  which gives it the same look. A "Save…" button that isn't a settings save (save a
  picture, save a snapshot) is marked `data-dirty="off"`. No separate "Not saved" badge. Saving one part never
  saves or throws away unsaved changes in another.
- **Steps in one card.** When one part of a card needs another saved first (sign in to
  a device, then pick from what it offers), keep both in the card, in order, split by
  a divider, each with its own button. Mark the later part `class="save-group"`: its
  button follows only its own fields. The later part stays greyed out, with a hint
  saying what it waits for, until the first step has worked.
- **Pick-and-go settings save themselves.** A single choice such as a drop-down
  (time zone) saves when it's picked, with a "Saved when you pick it." hint.
- **Fill once.** A form takes its values from the device once, when the page opens.
  Refreshes after that never write into a field, so nothing changes under the person
  typing (the Network page's device-name bug).
- **Passwords.** Every password field gets a Show button automatically (`/webui.js`);
  don't add your own. New passwords are asked for twice.
  When one is saved and a blank field keeps it, the empty field shows "Unchanged" as its
  placeholder (faded). Drop it when blank would mean something else, e.g. the Network
  page once another network's name is typed. The page is only told that one is saved,
  never the password.
- **Enter** moves to the next field in the card, and on the last one presses the
  card's main button.
- **Numbers** get − / + steppers automatically (`type="number"`).
- Check input in the browser for a quick message, and again on the device, which
  answers with a plain-language error.

## Sign-in and network

- Sign-in uses the sign-in page, never the browser's pop-up (Basic auth).
- Sign-in by approval at the device (optional, `WEBUI_APPROVAL`): a "No password?"
  card on the sign-in page. The device shows that someone is waiting (a flashing key
  or LED, via `auth::approvalPending()`), and one press approves within 20 s. It signs
  that browser in to one account (`WEBUI_APPROVAL_ACCOUNT`), never as admin.
- Who is signing in: with other accounts the sign-in page lists their names (the
  last one used is picked), or, with `WEBUI_SIGNIN_BY_PASSWORD`, there is no list and
  the password alone decides (admin first, then `users::checkByPassword()`), so every
  account needs its own password. With no other accounts it's just the admin password.
- First run asks for an admin password (at least 8 characters) before anything else.
- The setup hotspot is `APP_HOTSPOT_PREFIX` + the last 4 hex digits of the MAC, read
  from the chip (not from Wi-Fi, which reads zeros before the radio starts).
- Wi-Fi joins the strongest access point of the saved network and moves to a
  stronger one when it can.
- A backup network is tried when the main one can't be joined within 30 s or is
  lost for 30 s, before the setup hotspot. While on the backup, the device checks for
  the main network every 2 minutes and goes back when it's in range.
- **Fixed IP address** (Network > IP address) is kept per Wi-Fi network, by name, and
  for Ethernet, so a device moved to another site still gets an automatic address
  there. Before one is saved for the connection in use, the device asks the network
  (ARP) whether anything already answers on it and refuses if so. After connecting
  with a fixed address it checks the gateway answers within 8 s; if not, it uses an
  automatic address until it restarts or the address is saved again, and the page
  says so. The gateway may be blank (no internet needed): no gateway check then, so a
  wrong address isn't undone by itself. The recovery button's 10-second hold also puts every connection back to
  automatic. A restore applies fixed addresses from the next join, so nothing moves
  half-way through.
- Signing out all devices also closes their open pages and connections
  (`appSignedOut`), so everything has to sign in again.

## Icons

- **Optional.** A project without icons gets none: the icon addresses answer "no
  content" and browsers show their own blank icon, phones make one from the page.
  Nothing breaks.
- **Tab icon** (32 and 48 px PNG): a small, simple shape; the whole square may be
  used, since browsers don't crop it.
- **Home-screen icon** (180, 192 and 512 px PNG): a filled background (transparent
  corners turn black on some phones) and the subject inside the middle 80%, because
  phones cut it to their own shape (circle, squircle, rounded square).
- **Name under it** (`WEBUI_SHORT_NAME`): about 12 letters at most.
- **A new picture gets a new version** (`?v=` on its address, from the upload
  counter), so phones that kept the old one fetch the new one.
- **Upload card** (`WEBUI_CARD_ICON`): the picture is kept on the device; "Default
  icon" goes back to the project's own (or to none).
- A project that shouldn't be added to home screens sets `WEBUI_HOMESCREEN 0`: pages
  then link only the tab icon.

## Versions

- Firmware versions show as `v0.3.27` everywhere (`fwv()` in /webui.js adds the `v`
  if the build didn't), and builds are named the same way.
- **Shared files carry the firmware version** (`/touch.css?v=` + `FW_VERSION`, the
  same for scripts). An address with `?v=` is kept by browsers for good, so a page
  load after the first only fetches the page and its data; a firmware update gives
  new addresses. So every build gets its own version name (`-2`, `-3`... for test
  builds), or browsers keep the previous build's files.

## Memory

- **The big shared files go out gzipped** (touch.css, webui.js: `assets_gz.h`, about a fifth of the
  bytes): every request being sent holds up to ~12 KB of send buffers, and a first
  page load fetches several at once. After changing `styles.h` or `pages.h`, run
  `python3 tools/gzip_assets.py`; `test/build.sh` fails if it's out of date, and the
  device sends the plain file if a gzipped copy doesn't match its source. Only files
  with no project macros spliced in can be gzipped this way (not nav.js or restore.js).
- **A project gzips its own big pages and files too**, at build time from the text its
  build makes (`tools/gzip_assets.py --out <header> NAME=<file>...`), and sends them
  with `webui::sendGzip()`. ICONVER0 is kept in uncompressed blocks, so the icon
  version still goes in as the page is sent.
- **Too little memory: answer "busy".** Below `WEBUI_LOW_FREE` free or
  `WEBUI_LOW_BLOCK` biggest block, every request gets a short 503 before any of its
  answer is built; `webui.js` tries a read (GET) twice more, 0.6 s then 1.2 s later.
  A device with its own memory guard keeps it; this one is the floor for all.
- **Answers take turns** (`WEBUI_MAX_SENDING`, 2 on the ESP8266): pages, styles, JSON,
  scripts and icons go out at most that many at once, and the rest wait, paused, until one
  finishes (`WEBUI_TURN_WAIT_MS`, then "busy"). A refused stylesheet or script leaves a page
  broken (browsers don't try it again), so waiting beats refusing. A project sends its own
  big files with `sendPage`, `sendProgmem`, `sendGzip` or `sendInTurn()`, never a bare
  `send()` of a flash or LittleFS file.
- **Requests keep only the headers that are read** (`WEBUI_TRIM_HEADERS`, on for the
  ESP8266): the rest (~1 KB a request) go as soon as it arrives. A project that reads
  another header adds it to `WEBUI_KEEP_HEADERS`.
- **A page loads its data one request after another**, not all at once: each open
  request holds a send buffer, so ten requests together dip memory far lower than the
  same ten in a row (`(async()=>{ await a(); await b(); })()`).
  A page that loads its own data sets `window.wuiPageLoad` to that chain; the shared
  cards (sessions, accent, icon) wait for it before they load theirs.
- **Pages refresh through `wuiEvery(fn, ms, first)`**, never `setInterval`: it waits for
  each answer before the next wait, stops while the tab is hidden and refreshes as soon
  as it's shown again, so a phone in a pocket or a slow answer never piles up requests.
- **Long answers go out in pieces** (`sendPieces()`): a list or the backup is made a
  piece at a time as the connection takes it, never as one big String. A project's
  backup part can come in pieces too (`appBackupPiece()`).
- **The web task's stack is watched**: `webStackSpare()`, and a note whenever the most
  async_tcp has used grows by 256 bytes, with the request that came with it.
- **Memory notes say what was going on**: `webui::requestsNow()` lists the requests
  being answered, for a project's own notes on sudden drops.
- **A project without the device log gets every note** through `appNote()` (Wi-Fi,
  updates, restarts, sign-ins, memory), so its own log shows them beside its traffic.
- **The restart record keeps where memory was lowest**: what was being answered then
  (or "between requests"), shown on the Restarts card after the restart.
- **Wi-Fi's buffers are capped on boards without PSRAM** (`WEBUI_WIFI_BUFS`, default 12
  receive and 12 send): Arduino allows 32 of each, which a page load over Wi-Fi could
  turn into a ~55 KB dip. Needs the build to wrap `esp_wifi_init` (README).

## The plain page (ESP8266)

An ESP8266 has about 40 KB of memory free, and the shared pages (style sheet, tabs,
live refresh) take several requests at once. So a small ESP8266 device doesn't use them:
it has **one plain page of its own**, and takes only the network, sign-in, update and log
code from here. Use the shared pages on an ESP32, or on an ESP8266 only if the page is
what the device is for.

- **For setting up and finding faults, not for everyday use.** Everyday control belongs
  elsewhere (MQTT, Home Assistant). The page has: status, the log, firmware upload, and
  the name, Wi-Fi and server settings, each with a way back to the built-in value.
- **One request per page load.** A few lines of style inside the page; no style sheet,
  fonts, icons or images. The page is sent in pieces, a section at a time.
- **Nothing refreshes by itself.** The person reloads the page. A form posts, and the
  answer is a redirect to the page with one note at the top.
- **Scripts only for what can't be done without one**, inside the page, a few lines each,
  sending nothing until the person presses something: showing passwords, the Wi-Fi scan
  and the upload's progress. Every form still works with scripts off.
- **Every password field has a "Show password" box**, unticked. A saved password is never
  sent to the page; an empty field keeps it (for Wi-Fi: only for the same network).
- **Wi-Fi has a Scan button.** It scans only when pressed; a tap on a network fills in its
  name. Names are set as text, never as HTML.
- **The server runs only when it may be needed**, and its memory is free otherwise: until
  set-up is done, for 10 minutes after start-up, while the setup hotspot is open, when
  the device has lost the server it works for, when asked for (an MQTT message), and for
  30 minutes after each visit.
- Sign-in, wording and the rules for what needs the admin are the same as above.

## Wording

- Plain, short sentences in sentence case. Say what happened or what to do: "Use at
  least 8 characters.", not "Invalid input".
- Name things the way the person sees them: "Wi-Fi", "device name", "Update", the
  board's button by its printed label (`WEBUI_BUTTON_NAME`).
- No venue or person names in the code or pages; those belong in a device's settings.
