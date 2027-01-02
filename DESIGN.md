# Design rules (plain version)

When a rule changes, change it here and in the shared code, not in one project.

## The plain page (ESP8266)

An ESP8266 has about 40 KB of memory free, and the shared pages (style sheet, tabs,
live refresh) take several requests at once. So a small ESP8266 device doesn't use them:
it has **one plain page of its own**, and takes only the network, sign-in, update and log
code from here. Use the shared pages on an ESP32, or on an ESP8266 only if the page is
what the device is for (the `esp8266` branch has them).

`plain.h` is that page, with the parts every device needs. A project adds its own rows,
sections and routes with its hooks, in the same style, and doesn't copy the page.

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
- **Only the admin** sees anything but the sign-in form. Every route that changes something
  checks `plain::isAdmin()` first, and text from people or the air goes through `plain::esc()`.
- **Phone first.** Check the page at 390 px wide as well as on a desktop.

## Wording

- Plain, short sentences in sentence case. Say what happened or what to do: "Use at
  least 8 characters.", not "Invalid input".
- Name things the way the person sees them: "Wi-Fi", "device name", "Update", the
  board's button by its printed label (`WEBUI_BUTTON_NAME`).
- No venue or person names in the code or pages; those belong in a device's settings.
