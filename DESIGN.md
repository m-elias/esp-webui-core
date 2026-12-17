# Design rules

Every project's pages follow these, so the projects look and behave the same and a
problem solved once stays solved. When a rule changes, change it here and in the
shared code, not in one project.

## Layout

- **Phone first.** Check every page at 390 px wide as well as on a desktop.
- **Cards.** Everything sits in a `.card` with a `WEBUI_H2` title. Cards that belong
  together go in `.card-cols` (side by side when there's room, stacked on phones);
  a column of short cards beside a tall one goes in `.col`.
- **Buttons.** A lone button sits centred under the card's content, sized to its
  label. Two buttons share a `.btn-row` only when both labels are short (about 14
  characters or less, e.g. "Save colour" / "Default"); otherwise each gets its own
  row, or the second action goes in its own card (Sign out is in "This device", not
  beside "Change admin password").
- **Button colours.** The main action is the accent colour (`touch-button`); others
  are grey (`secondary`); anything that erases or signs everyone out is red
  (`danger`) and asks for confirmation.
- **Read-only values** are `.status-item` rows, or `.tiles` for a group of short ones.
- **Messages** float at the bottom of the screen (`msg()` in /webui.js, using the
  page's `#msg` box): green for done (goes after 4 s), red for a problem (stays until
  tapped). The page never scrolls or jumps to show one; pages don't define their own
  `msg()`.
- **Tabs.** Few enough to fit one row on a phone, with a short label for phones
  (`WEBUI_TABS`). Browser tabs read `<page> - <device name>`, set in the page head so
  the old name never shows.

## Forms

- **Fill once.** A form takes its values from the device once, when the page opens.
  Refreshes after that never write into a field, so nothing changes under the person
  typing (the Network page's device-name bug).
- **Passwords.** Every password field gets a Show button automatically (`/webui.js`);
  don't add your own. New passwords are asked for twice.
- **Enter** moves to the next field in the card, and on the last one presses the
  card's main button.
- **Numbers** get − / + steppers automatically (`type="number"`).
- Check input in the browser for a quick message, and again on the device, which
  answers with a plain-language error.

## Sign-in and network

- Sign-in uses the sign-in page, never the browser's pop-up (Basic auth).
- First run asks for an admin password (at least 8 characters) before anything else.
- The setup hotspot is `APP_HOTSPOT_PREFIX` + the last 4 hex digits of the MAC, read
  from the chip (not from Wi-Fi, which reads zeros before the radio starts).
- Wi-Fi joins the strongest access point of the saved network and moves to a
  stronger one when it can.
- A backup network is tried when the main one can't be joined within 30 s or is
  lost for 30 s, before the setup hotspot. While on the backup, the device checks for
  the main network every 2 minutes and goes back when it's in range.
- Signing out all devices also closes their open pages and connections
  (`appSignedOut`), so everything has to sign in again.

## Wording

- Plain, short sentences in sentence case. Say what happened or what to do: "Use at
  least 8 characters.", not "Invalid input".
- Name things the way the person sees them: "Wi-Fi", "device name", "Update", the
  board's button by its printed label (`WEBUI_BUTTON_NAME`).
- No venue or person names in the code or pages; those belong in a device's settings.
