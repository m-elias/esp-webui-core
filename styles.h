// esp-webui-core — touch-friendly web UI styles
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Adapted from TouchFriendlyStyles.h in Firmware_Teensy_AiO-New-Dawn
// (https://github.com/m-elias/Firmware_Teensy_AiO_26), which is
// copyright 2025 by the AOG Group and licensed under the GNU GPL v3 or later.
// Additions for this project (from ESP32-DMX-Deck) are marked "additions".

#pragma once
#include <Arduino.h>

const char TOUCH_CSS[] PROGMEM = R"rawliteral(
/* Reset and base styles */
* {
    box-sizing: border-box;
    -webkit-tap-highlight-color: transparent;
}

body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
    font-size: 18px; /* Larger base font for readability */
    line-height: 1.6;
    margin: 0;
    padding: 0;
    background: linear-gradient(135deg, #1e3c72 0%, #2a5298 100%);
    background-attachment: fixed;
    color: #ffffff;
    -webkit-text-size-adjust: 100%; /* Prevent font scaling in landscape */
}

.container {
    max-width: 1024px;
    margin: 0 auto;
    padding: 15px;
}

/* Typography */
h1 {
    font-size: 28px;
    margin: 15px 0 10px;
    color: #ffffff;
    text-align: center;
}

h2 {
    font-size: 20px;
    margin: 15px 0 10px;
    color: #ffffff;
    border-bottom: 2px solid rgba(255, 255, 255, 0.3);
    padding-bottom: 8px;
    text-align: center;
}

/* Touch-friendly navigation */
.nav-menu {
    list-style: none;
    padding: 0;
    margin: 20px 0;
}

.nav-menu li {
    margin: 10px 0;
}

.nav-menu a,
.touch-button {
    display: block;
    padding: 20px 25px;
    background: var(--accent);
    color: white;
    text-decoration: none;
    border-radius: 10px;
    font-size: 20px;
    text-align: center;
    transition: all 0.2s;
    border: none;
    cursor: pointer;
    min-height: 60px; /* Ensure minimum touch target */
    display: flex;
    align-items: center;
    justify-content: center;
}

.nav-menu a:active,
.touch-button:active {
    background: var(--accent-dk);
    transform: scale(0.98);
}

/* Status indicators */
.status {
    padding: 15px;
    background: #ecf0f1;
    border-radius: 10px;
    margin: 15px 0;
    font-size: 18px;
    text-align: center;
}

.status.success {
    background: #2ecc71;
    color: white;
}

.status.error {
    background: #e74c3c;
    color: white;
}

/* The page's message box floats at the bottom of the screen (pages never jump to show it). */
#msg.status {
    position: fixed; left: 50%; bottom: 16px; transform: translateX(-50%);
    width: min(92vw, 560px); margin: 0; z-index: 1000; cursor: pointer;
    box-shadow: 0 6px 24px rgba(0,0,0,.45);
}

/* Form elements */
.form-group {
    margin: 15px 0;
    color: #2c3e50;
}

label {
    display: block;
    font-size: 18px;
    margin-bottom: 10px;
    font-weight: 500;
    color: #2c3e50;
}

input[type="text"],
input[type="number"],
input[type="password"],
select {
    width: 100%;
    padding: 15px;
    font-size: 18px;
    border: 2px solid #bdc3c7;
    border-radius: 8px;
    background: white;
    -webkit-appearance: none; /* Remove iOS styling */
}

input[type="text"]:focus,
input[type="number"]:focus,
input[type="password"]:focus,
select:focus {
    outline: none;
    border-color: var(--accent);
}

/* Touch-friendly toggle switches */
.toggle-switch {
    position: relative;
    display: inline-block;
    width: 80px;
    height: 44px;
}

.toggle-switch input {
    opacity: 0;
    width: 0;
    height: 0;
}

.toggle-slider {
    position: absolute;
    cursor: pointer;
    top: 0;
    left: 0;
    right: 0;
    bottom: 0;
    background-color: #ccc;
    border-radius: 34px;
    transition: .3s;
}

.toggle-slider:before {
    position: absolute;
    content: "";
    height: 36px;
    width: 36px;
    left: 4px;
    bottom: 4px;
    background-color: white;
    border-radius: 50%;
    transition: .3s;
}

input:checked + .toggle-slider {
    background-color: #2ecc71;
}

input:checked + .toggle-slider:before {
    transform: translateX(36px);
}

/* Touch-friendly sliders */
input[type="range"] {
    -webkit-appearance: none;
    width: 100%;
    height: 44px;
    background: transparent;
    margin: 10px 0;
}

input[type="range"]::-webkit-slider-track {
    width: 100%;
    height: 8px;
    background: #bdc3c7;
    border-radius: 4px;
}

input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none;
    width: 44px;
    height: 44px;
    background: var(--accent);
    border-radius: 50%;
    cursor: pointer;
    margin-top: -18px;
}

/* Grid layout for tablets */
.grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
    gap: 15px;
    margin: 15px 0;
}

.card {
    background: white;
    border-radius: 10px;
    padding: 15px;
    box-shadow: 0 2px 5px rgba(0,0,0,0.1);
    margin-bottom: 15px;
    color: #2c3e50;
}

/* Responsive tables */
.table-container {
    overflow-x: auto;
    -webkit-overflow-scrolling: touch;
}

table {
    width: 100%;
    border-collapse: collapse;
    font-size: 16px;
}

th, td {
    padding: 15px;
    text-align: left;
    border-bottom: 1px solid #ecf0f1;
}

/* Loading spinner */
.spinner {
    display: inline-block;
    width: 40px;
    height: 40px;
    border: 4px solid #f3f3f3;
    border-top: 4px solid var(--accent);
    border-radius: 50%;
    animation: spin 1s linear infinite;
}

@keyframes spin {
    0% { transform: rotate(0deg); }
    100% { transform: rotate(360deg); }
}

/* Status items in cards */
.status-item {
    display: flex;
    justify-content: space-between;
    padding: 10px 0;
    border-bottom: 1px solid #ecf0f1;
    font-size: 18px;
}

.status-item:last-child {
    border-bottom: none;
}

.status-item span:last-child {
    font-weight: 600;
    color: #2c3e50;
}

/* Info section */
.info {
    margin-top: 40px;
    padding: 20px;
    background: rgba(255, 255, 255, 0.15);
    border-radius: 10px;
    text-align: center;
    font-size: 16px;
    color: #ffffff;
    font-weight: 500;
}

.info p {
    margin: 5px 0;
}

.info span {
    color: #ffffff;
    font-weight: 600;
}

/* Media queries for different tablet sizes */
@media (max-width: 768px) {
    body {
        font-size: 16px;
    }
    
    h1 {
        font-size: 28px;
    }
    
    .container {
        padding: 15px;
    }
    
    .nav-menu a,
    .touch-button {
        padding: 15px 20px;
        font-size: 18px;
    }
}

/* Disable hover effects on touch devices */
@media (hover: none) {
    .nav-menu a:hover,
    .touch-button:hover {
        background: var(--accent);
    }
}
/* ---- additions ---- */
.badge { display:inline-block; padding:2px 12px; border-radius:12px; font-size:15px; font-weight:600; }
.badge.ok { background:#2ecc71; color:#fff; }
.badge.warn { background:#f39c12; color:#fff; }
.badge.ap { background:#9b59b6; color:#fff; }
.net-list { list-style:none; padding:0; margin:0; }
.net-list li { display:flex; justify-content:space-between; align-items:center; padding:14px 10px;
  border-bottom:1px solid #ecf0f1; cursor:pointer; min-height:52px; }
.net-list li:active { background:#ecf0f1; }
.net-list .rssi { color:#7f8c8d; font-size:15px; white-space:nowrap; margin-left:10px; }
.touch-button.secondary { background:#7f8c8d; }
.touch-button.danger { background:#e74c3c; }
.touch-button:disabled { opacity:.5; }
.row { display:flex; gap:10px; align-items:center; }
.row input { flex:1; }
.hint { color:#7f8c8d; font-size:15px; margin:6px 0 0; }
.home-btn { display:inline-flex; width:auto; min-height:52px; padding:10px 22px; margin:10px 0; }
/* Page header: compact Home button and the title on one line */
.topbar { display:flex; align-items:center; gap:12px; margin:4px 0 14px; }
.topbar .home-btn { width:52px; min-height:52px; padding:0; margin:0; flex:none; justify-content:center; }
.topbar h1 { flex:1; margin:0; padding-right:64px; text-align:center; overflow-wrap:anywhere; }
.status-item span:last-child { overflow-wrap:anywhere; min-width:0; }
#msg { display:none; }
.progress { height:14px; background:#ecf0f1; border-radius:7px; overflow:hidden; margin:10px 0 4px; }
.progress .bar { height:100%; width:0; background:var(--accent); transition:width .2s; }
.sig { display:inline-flex; align-items:center; gap:8px; white-space:nowrap; }
.sigbar { width:80px; height:10px; background:#ecf0f1; border-radius:5px; overflow:hidden; flex:none; }
.sigbar i { display:block; height:100%; border-radius:5px; }
input[type="range"]::-webkit-slider-runnable-track { height:8px; background:#bdc3c7; border-radius:4px; }
input[type="range"]::-moz-range-track { height:8px; background:#bdc3c7; border-radius:4px; }
input[type="range"]::-moz-range-thumb { width:40px; height:40px; border:0; background:var(--accent); border-radius:50%; }
/* Channel strips: label, fader, value. Rows (phone) or columns (tablet/desktop). */
.strip { user-select:none; -webkit-user-select:none; }
.strip .lbl { flex:none; line-height:1.15; min-width:0; }
.strip .lbl .num { display:block; font-size:.75em; color:#7f8c8d; min-height:1.15em; }
.strip .lbl .nm { display:-webkit-box; -webkit-line-clamp:2; -webkit-box-orient:vertical; overflow:hidden;
  font-weight:bold; overflow-wrap:anywhere; }                              /* names wrap to 2 lines */
.strip .v { flex:none; font-variant-numeric:tabular-nums; }
.strip.locked .knob { background:#95a5a6; }
/* --k = handle size, --g = grab area (set by the page script from the strip spacing) */
.strips { --k:40px; --g:52px; }
.fader { position:relative; --f:0; touch-action:pan-y; }
.fader::before, .fader .fill { content:""; position:absolute; background:#bdc3c7; border-radius:4px; }
.fader .fill { background:var(--accent); }
.fader .knob { position:absolute; width:var(--k); height:var(--k); border-radius:50%; background:var(--accent);
  box-shadow:0 1px 3px rgba(0,0,0,.3); touch-action:none; }                  /* only the handle grabs */
.fader .knob::after { content:""; position:absolute; border-radius:50%;
  inset:calc((var(--k) - var(--g)) / 2); }                                     /* grab area, up to 1.5x the handle */
.strips.rows .strip { display:flex; align-items:center; gap:10px; }
.strips.rows .strip .lbl { width:84px; }
.strips.rows .strip .v { width:36px; text-align:right; }
.strips.rows .fader { flex:1; height:calc(var(--k) + 4px); }
.strips.rows .fader::before { left:0; right:0; top:calc(50% - 4px); height:8px; }
.strips.rows .fader .fill { left:0; top:calc(50% - 4px); height:8px; width:calc(var(--k) / 2 + (100% - var(--k)) * var(--f)); }
.strips.rows .fader .knob { top:2px; left:calc((100% - var(--k)) * var(--f)); }
.strips.cols { display:grid; grid-template-columns:repeat(8, minmax(0, 1fr)); gap:14px 4px; }  /* rows of 8 */
.strips.cols.c12 { grid-template-columns:repeat(12, minmax(0, 1fr)); }                       /* 2 rows of 12 */
.strips.cols.c24 { grid-template-columns:repeat(24, minmax(0, 1fr)); }                       /* 1 row of 24 */
@media (min-width:1200px) { .container.mixwide { max-width:1440px; } }        /* room for 1x24 on the Mix page */
.strips.cols .strip { display:flex; flex-direction:column; align-items:center; gap:6px; font-size:.85em; min-width:0; }
.strips.cols .strip .lbl { width:100%; text-align:center; font-size:clamp(.7em, calc(var(--k) / 3.2), 1em); }
.strips.cols .strip .lbl .nm { height:2.3em; }                             /* same height so faders line up */
.strips.cols .fader { width:calc(var(--k) + 4px); height:clamp(140px, 30vh, 220px); }
.strips.cols.c12 .fader, .strips.cols.c24 .fader { height:220px; }
.strips.cols .fader::before { top:0; bottom:0; left:calc(50% - 4px); width:8px; }
.strips.cols .fader .fill { left:calc(50% - 4px); width:8px; bottom:0; height:calc(var(--k) / 2 + (100% - var(--k)) * var(--f)); }
.strips.cols .fader .knob { left:2px; bottom:calc((100% - var(--k)) * var(--f)); }
.ip-fields { display:grid; grid-template-columns:1fr 1fr; gap:0 12px; }   /* Network > IP address */
.ip-fields .form-group { min-width:0; }
.card > .status.warn-box { margin:0 0 12px; font-size:15px; text-align:left; }
.status.warn-box a, .status.error a { color:inherit; font-weight:600; text-decoration:underline; }
.status.warn-box { display:block; background:#e67e22; color:#fff; }
.stepper { display:flex; align-items:stretch; gap:6px; flex:1; min-width:0; }
.stepper input { flex:1; min-width:0; text-align:center; -moz-appearance:textfield; }
.stepper input::-webkit-inner-spin-button, .stepper input::-webkit-outer-spin-button { -webkit-appearance:none; margin:0; }
.stepper button { width:56px; flex:none; border:0; border-radius:10px; background:var(--accent); color:#fff;
  font-size:28px; line-height:1; cursor:pointer; touch-action:manipulation; user-select:none; -webkit-user-select:none; }
.stepper button:active { background:var(--accent-dk); }
.ed-note { color:#27ae60; font-weight:bold; min-height:1.3em; margin:6px 0 0; }
.seg { display:flex; border-radius:8px; overflow:hidden; border:1px solid #bdc3c7; }
.seg button { flex:1; border:0; padding:10px; background:#fff; color:#2c3e50; font-size:1em; cursor:pointer; }
.seg button.on { background:var(--accent); color:#fff; }
.btn-row { display:flex; gap:10px; flex-wrap:wrap; align-items:flex-start; }   /* a "Not saved" badge under one button doesn't stretch the other */
.btn-row .touch-button { flex:1; min-width:150px; white-space:nowrap; }   /* stack rather than wrap text */
.file-name { margin:8px 0 0; font-weight:bold; overflow-wrap:anywhere; }
.status-item { gap:12px; flex-wrap:wrap; align-items:center; }
.status-item span:last-child { text-align:right; margin-left:auto; }
.status a, .card a.addr { color:inherit; font-weight:600; text-decoration:underline; }
.card a.addr { color:var(--accent-lt); display:block; }
/* Musicians: aux ticks, list on the Users page, the name bar on a musician's page */
.auxgrid { display:grid; grid-template-columns:repeat(auto-fill,minmax(130px,1fr)); gap:6px; margin:8px 0; }
.auxgrid label { display:flex; align-items:center; gap:8px; padding:8px 10px; border:1px solid #3a4658; border-radius:8px;
  cursor:pointer; font-size:.95em; margin:0; }
.auxgrid input { width:22px; height:22px; flex:none; margin:0; }
.auxgrid label.on { border-color:var(--accent); background:color-mix(in srgb, var(--accent) 22%, transparent); }
.mus { background:#1e2633; border:1px solid #344156; border-radius:10px; margin:10px 0; }
.mus.open { border-color:#e0a030; box-shadow:inset 0 0 0 1px #e0a030; }   /* editing: amber, as in the DMX Deck */
.mus.open .mus-edit { color:#f0c27b; }
.mus-head { display:flex; align-items:center; gap:6px 10px; flex-wrap:wrap; cursor:pointer; padding:12px 14px; }
.mus-head:active { background:#263041; border-radius:10px; }
.mus-edit { margin-left:auto; color:var(--accent-lt); font-weight:600; white-space:nowrap; }
.mus-edit::after { content:" \203A"; font-size:1.3em; line-height:0; }
.mus.open .mus-edit::after { content:" \2039"; }
.mus-ed { padding:0 14px 14px; }
.mus-head b { font-size:1.1em; }
.mus-sub { color:#93a0b3; font-size:.9em; flex-basis:100%; }
.whoami { display:flex; align-items:center; gap:10px; flex-wrap:wrap; }
.whoami b { font-size:1.15em; margin-right:auto; }

/* ---- Dark theme: easier on the eyes in a dim booth ---------- */
/* Accent colour: set by the admin (Settings > Appearance), served as /theme.css */
:root { color-scheme:dark; --accent:#4a8fcc;
  --accent-dk:color-mix(in srgb, var(--accent) 82%, #000);
  --accent-btn:color-mix(in srgb, var(--accent) 70%, #000);   /* deeper for buttons: light text reaches ~5:1 */
  --accent-btn-dk:color-mix(in srgb, var(--accent) 58%, #000);
  --accent-lt:color-mix(in srgb, var(--accent) 65%, #fff);
  --on-color:#d5dbe2; }                                  /* text on coloured buttons/badges: softer than white */
body { background:linear-gradient(135deg, #0b1322 0%, #13213a 100%) fixed; }
.card { background:#1c2533; color:#d5dbe2; box-shadow:0 2px 8px rgba(0,0,0,.45); }
.card h2 { color:#d5dbe2 !important; border-color:#2d3848 !important; }
.form-group, label, .status-item span:last-child { color:#d5dbe2; }
.status-item, th, td, .net-list li { border-color:#2d3848 !important; }
.status { background:#2d3848; }
input[type="text"], input[type="number"], input[type="password"], select {
  background:#121a26; color:#d5dbe2; border-color:#3a4658; }
input::placeholder { color:#6b778a; }
.hint, .strip .lbl .num, .net-list .rssi { color:#93a0b3; }
.touch-button.secondary { background:#4a5567; }
.net-list li:active { background:#2d3848; }
.progress, .sigbar { background:#2d3848; }
.fader::before { background:#3a4658; }
.seg { border-color:#3a4658; }
.seg button { background:#121a26; color:#d5dbe2; }
.seg button.on { background:var(--accent); color:#fff; }
/* Unselected choices still look like buttons: a raised slate tile with dividers */
.seg button { background:#3a4658; color:#e4e8ec; }
.seg button + button { border-left:1px solid #26303f; }
.seg button:not(.on):hover { background:#465468; }
/* Nothing to do: clearly greyed, not just another grey button */
.touch-button:disabled { opacity:.35; cursor:default; box-shadow:none; transform:none; }
.touch-button:disabled { background:#2d3848; color:#8794a8; }   /* greyed out */
/* A Save button with something to save: accent colour and a thin light ring just inside
   its edge (see /webui.js). An inset shadow takes no space, so nothing moves. */
.touch-button.dirty, .touch-button[data-dirty="own"]:not(:disabled) { background:var(--accent-btn); opacity:1;
  box-shadow:inset 0 0 0 2px rgba(255,255,255,.75); }
.toggle-slider { background-color:#4a5567; }
.info { background:rgba(255,255,255,.08); }
.ed-note { color:#2ecc71; }
.card { background:#26303f; }
input[type="text"], input[type="number"], input[type="password"], select { background:#1a2230; }
.status-item, th, td, .net-list li { border-color:#36414f !important; }
.touch-button, .stepper button, .seg button.on, .badge, .status.success, .status.error, .status.warn-box { color:var(--on-color); }
.touch-button svg, .home-btn svg { fill:var(--on-color); }
.badge.ok { background:#1e8449; }
.status.success { background:#1e8449; }
.toggle-slider:before { background-color:#cfd5dd; }
input:checked + .toggle-slider { background-color:#1e8449; }
.nav-menu a { color:var(--on-color); }
.nav-menu svg { fill:var(--on-color); }
/* Contrast (WCAG AA, 4.5:1) for text on coloured surfaces */
.touch-button, .stepper button, .seg button.on, .nav-menu a { background:var(--accent-btn); }
.touch-button:active, .stepper button:active, .nav-menu a:active { background:var(--accent-btn-dk); }
.touch-button.secondary { background:#4a5567; }
.touch-button.danger, .status.error { background:#b03a2e; }
.badge.ok, .status.success, input:checked + .toggle-slider { background:#1a7342; }
.badge.ap { background:#7d3c98; }
.badge.warn { background:#f39c12; color:#1a1a1a; }            /* dark text on yellow/orange */
.status.warn-box { background:#a84d0c; color:var(--on-color); }   /* deeper orange, light text 4.7:1 */
.warn-box .touch-button { background:rgba(0,0,0,.3) !important; color:var(--on-color) !important; }
.badge { background:#4a5567; color:var(--on-color); }
.badge.ok { background:#1a7342; }
.badge.warn { background:#f39c12; color:#1a1a1a; }
/* Drop-down lists: a chevron, since the native arrow is hidden */
select { padding-right:48px; cursor:pointer;
  background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='16' height='10' viewBox='0 0 16 10'%3E%3Cpath d='M1 1l7 7 7-7' fill='none' stroke='%23cfd5dd' stroke-width='2.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E");
  background-repeat:no-repeat; background-position:right 18px center; background-size:16px 10px; }
/* Settings: cards side by side (300 px+ each). Cards in a row stretch to the
   same height, and a row's cards widen to fill it, so there are no gaps. */
.card-cols { display:flex; flex-wrap:wrap; gap:15px; margin-bottom:15px; }
/* .cards: a page's cards flowing into as many columns as fit (one on phones), each
   card straight under the one before it, so short and tall cards leave no gaps.
   Reading order runs down the first column, then the next. */
.cards { columns:400px; column-gap:15px; }
/* Wide screens: room for a third column of cards (and wider rows elsewhere). */
@media (min-width:1400px) { .container { max-width:1340px; } }
.cards > .card, .cards > * > .card, .cards > .info { break-inside:avoid; margin:0 0 15px; }
.cards > .card:first-child { margin-top:0; }
/* Placed by /webui.js (two or more columns): cards positioned left to right into the
   shortest column. */
.cards.placed { columns:auto; position:relative; }
.cards.placed > .card, .cards.placed > * > .card, .cards.placed > .info { margin:0; }
.card-cols > .card { flex:1 1 300px; margin:0; min-width:0; }
/* A column of cards inside a row (e.g. two short cards beside a tall one) */
.card-cols > .col { flex:1 1 300px; display:flex; flex-direction:column; gap:15px; min-width:0; }
.card-cols > .col > .card { margin:0; flex:1 1 auto; }
/* Home: the navigation buttons sit in cards; Configuration gets two columns when wide */
.nav-card .nav-menu { margin:0; }
.card-cols > .nav-card.wide { flex:2 1 420px; }
.nav-card.wide .nav-menu { display:grid; grid-template-columns:repeat(auto-fill,minmax(230px,1fr)); gap:10px; }
.nav-card.wide .nav-menu li { margin:0; }
/* A lone button in a card sits centred under the card's title */
.card > .touch-button { display:flex; width:fit-content; margin-left:auto; margin-right:auto; }
.card > .status-item + .touch-button, .card > .hint + .touch-button { margin-top:12px; }   /* e.g. Sign out under "Signed in as" */
/* Info rows as small tiles. Flex-wrap: each row's tiles stretch to fill
   the width, so there are never empty gaps (2 across on a phone). */
.tiles { display:grid; grid-template-columns:repeat(auto-fill,minmax(140px,1fr)); gap:8px; margin:4px 0 12px; }   /* a short last row keeps the column width */
.tiles .status-item { flex:1 1 140px; flex-direction:column; align-items:flex-start; justify-content:flex-start; gap:4px;
  background:#1d2532; border:0 !important; border-radius:10px; padding:8px 12px; margin:0; min-width:0; }
.tiles .status-item > span:first-child { font-size:.8em; color:#93a0b3; }
.tiles .status-item > span:last-child, .tiles .status-item > label { font-size:1em; text-align:left; overflow-wrap:anywhere; }
.tiles .status-item a.addr { display:block; }
/* Tile values: each line stays whole (shrunk a little, or the tile goes two wide). */
.tiles .status-item .tv .tl, .tiles .status-item .tv a.addr { display:block; white-space:nowrap; overflow-wrap:normal; text-align:left; margin-left:0; }
.tiles .status-item > span.tv { overflow-wrap:normal; max-width:100%; }
.tiles .status-item.wide { grid-column:span 2; }
.tiles .badge { white-space:nowrap; text-align:left; line-height:1.4; }
.tiles .sig { white-space:normal; flex-direction:column; align-items:flex-start; justify-content:flex-start; gap:2px; }
.tiles .status-item > *:last-child { margin-left:0; text-align:left; }   /* values sit under their label */
.stepper { max-width:380px; }                 /* number fields don't need the full card width */
/* Tab bar: one row, sticks to the top. Short labels on phones. */
.tabbar { position:sticky; top:0; z-index:8; background:#16202e; border-bottom:1px solid #2c3a4e; }
.tabbar .tabs { display:flex; max-width:1024px; margin:0 auto; border:1px solid #3a4658; border-radius:8px; overflow:hidden; }
.tabbar { padding:8px 10px; }
/* Tabs size to their labels (spare width shared out), so the text can be
   larger: about 17px on a typical phone, scaling down on narrow ones. */
.tabbar .tabs a { flex:1 1 auto; text-align:center; padding:11px 4px; color:#d5dbe2; background:#1a2230; text-decoration:none;
  font-size:clamp(14px, 4.4vw, 17px); font-weight:500; white-space:nowrap; }
.tabbar .tabs a + a { border-left:1px solid #3a4658; }
.tabbar .tabs a.on { background:var(--accent-btn); color:var(--on-color); }
.tabbar .tabs .lg { display:none; }
@media (min-width:640px) { .tabbar .tabs .lg { display:inline; } .tabbar .tabs .sm { display:none; } .tabbar .tabs a { font-size:16px; } }
.tabbar .tabs.op { border:0; justify-content:space-between; align-items:center; padding:8px 15px; color:#b8c2cc; font-size:14px; }
.tabbar .tabs.op a { flex:none; padding:6px 0; border:0; color:#dde2e8; text-decoration:underline; }
.pinline { max-width:1024px; margin:6px auto 0; display:flex; flex-wrap:wrap; justify-content:center; gap:6px; }
/* Pinned tiles: one chip each; tapping a chip unpins it */
.pchip { display:inline-flex; align-items:center; gap:5px; max-width:100%; padding:3px 10px; border-radius:999px;
  background:#1d2532; border:1px solid #2f3b4d; color:#dde2e8; font:600 13px/1.4 inherit; font-family:inherit; cursor:pointer;
  white-space:nowrap; overflow:hidden; text-overflow:ellipsis; }
.pchip .badge { padding:0 6px; font-size:12px; }
.pchip .dot { display:inline-block; width:8px; height:8px; border-radius:50%; margin-right:2px; }
.pchip .pd, .pchip .badge { flex:none; }        /* a chip with several details: only the first (the network's name) gives way */
.pchip .badge + .pd { flex:0 1 auto; min-width:0; overflow:hidden; text-overflow:ellipsis; }
.pchip .pd + .pd::before { content:"\00b7"; margin-right:5px; opacity:.6; }
.pchip.lost { cursor:default; border-color:#7a3a35; }
/* The pin on each info tile */
.status-item.tb { position:relative; padding-right:30px; }
.status-item.tb { cursor:pointer; -webkit-tap-highlight-color:transparent; }
.tpin { position:absolute; top:8px; right:10px; color:#5d6a7d; display:flex; pointer-events:none; }
.tpin svg { transform:rotate(45deg); }
.status-item.tb:hover .tpin { color:#93a0b3; }
.status-item.pinned { box-shadow:inset 0 0 0 1px var(--accent); }
.status-item.pinned .tpin { color:var(--accent); }
.status-item.pinned .tpin svg { transform:none; }
.dot.ok { background:#2ecc71; } .dot.mid { background:#f0a030; } .dot.bad { background:#e74c3c; }
.h2note { font-size:.75em; font-weight:400; color:#93a0b3; }
/* Tabs: on wide screens the labels read like the card titles */
@media (min-width:900px) { .tabbar .tabs a { font-size:18px; font-weight:600; padding:12px 4px; } }
/* Operator bar: same look as the tabs */
.tabbar .tabs.op { border:1px solid #3a4658; padding:0; }
.tabbar .tabs.op .opname b { font-weight:600; color:#e2e6ec; }
.tabbar .tabs.op span { min-width:0; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; flex:1; padding:11px 14px; background:#1a2230; text-align:left; }
.tabbar .tabs.op a { flex:none; padding:11px 18px; text-decoration:none; border-left:1px solid #3a4658; }
.banner-slot { margin:0 0 15px; height:42px; }   /* fixed: a banner can never move the cards */
.banner-slot .status { height:42px; box-sizing:border-box; white-space:nowrap; overflow:hidden; text-overflow:ellipsis; }
.banner-slot .status { margin:0; padding:8px 14px; font-size:16px; line-height:1.4; border:1px solid transparent; }
.banner-slot .status.ghost { visibility:hidden; display:block; }
.banner-slot .status + .status { margin-top:8px; }
.bn-btn { margin:-4px 0 -4px 10px; padding:2px 12px; border-radius:6px; border:1px solid currentColor; background:transparent; color:inherit; font-size:15px; cursor:pointer; }
.opt-grid { display:grid; grid-template-columns:repeat(auto-fit,minmax(260px,1fr)); gap:10px 24px; margin-top:16px;
  padding-top:14px; border-top:1px solid #3a4658; align-items:start; }

/* ---- M-400 pages ---- */
.mono { font-family:ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }
.mixbar { display:flex; flex-wrap:wrap; gap:12px 16px; align-items:flex-end; }
/* Fader speed and layout, under the faders: side by side, stacked on phones */
.viewctl { display:flex; flex-wrap:wrap; justify-content:center; gap:12px 28px; margin-top:16px; }
.viewctl > div { display:flex; flex-direction:column; align-items:center; gap:6px; flex:0 1 300px; }
.viewctl .hint { margin:0; }
.viewctl .seg { width:100%; }
.master-card .strips.rows .strip .lbl { width:150px; }
.master-in { padding-bottom:12px; margin-bottom:14px; border-bottom:1px solid #2d3848; }   /* master inside the fader card */
.strips.master .fill, .strips.master .knob { background:#d68910; }
.mutebtn { flex:none; min-width:76px; height:40px; margin-left:8px; padding:0 12px; border-radius:8px; border:1px solid #4a5568;
  background:#2d3848; color:#e8edf3; font-size:15px; font-weight:600; cursor:pointer; }
.mutebtn.on { background:#c0392b; border-color:#e74c3c; color:#fff; }
.mutebtn:disabled { opacity:.5; cursor:default; }
.master-card.muted .fill, .master-card.muted .knob { background:#6b7280; }   /* muted: fader greyed */
.master-card.muted .v { color:#e74c3c; }
.strip.unknown .knob { background:#5b6678; }
.strip.unknown .fill { opacity:0; }
.strip .v { cursor:pointer; }
.strips.rows .strip .v { width:52px; }
.strips.cols .strip .v { font-size:.85em; }
.badge.bad { background:#b03a2e; color:var(--on-color); }
.tiles.counters { grid-template-columns:repeat(auto-fill,minmax(100px,1fr)); }
.tiles .status-item.bad > span:last-child { color:#ff8a7a; font-weight:bold; }
.chips { display:flex; flex-wrap:wrap; gap:8px; margin:6px 0 10px; }
.chip { border:1px solid #3a4658; background:#1a2230; color:#d5dbe2; border-radius:16px; padding:6px 12px;
  font:14px ui-monospace, Menlo, Consolas, monospace; cursor:pointer; }
.chip:active { background:#2d3848; }
h3.sub { font-size:16px; margin:14px 0 4px; color:#93a0b3; font-weight:600; }
.builder { display:grid; grid-template-columns:repeat(auto-fill, minmax(150px, 1fr)); gap:0 12px; }
.builder .form-group { margin:8px 0; }
.builder label { font-size:15px; margin-bottom:4px; }
.logbar { display:flex; flex-wrap:wrap; gap:10px 16px; align-items:center; margin-bottom:8px; }
.chk { display:flex; align-items:center; gap:8px; margin:0; font-size:16px; cursor:pointer; }
.chk input { width:22px; height:22px; }
.mini { border:1px solid #3a4658; background:#1a2230; color:#d5dbe2; border-radius:8px; padding:6px 12px; font-size:14px;
  cursor:pointer; text-decoration:none; }
.log { height:360px; overflow-y:auto; background:#121a26; border:1px solid #3a4658; border-radius:8px; padding:6px 8px;
  font-size:13px; line-height:1.45; }
.log .l { display:flex; gap:8px; white-space:nowrap; }
.log .t { color:#6b778a; flex:none; }
.log .a { flex:none; width:1em; text-align:center; }
.log .x { flex:1; overflow:hidden; text-overflow:ellipsis; }
.log .r { color:#93a0b3; flex:none; }
.log .d0 .a { color:#7fb3e0; } .log .d1 .a { color:#2ecc71; } .log .d2 { color:#b8c2cc; font-style:italic; }
.log .d3, .log .d3 .a { color:#ff8a7a; }
.log .poll { opacity:.6; }
.btn-row a.touch-button { text-decoration:none; }
/* Musician bar: smaller buttons so more of the name shows (after the .op rules above) */
.tabbar .tabs.op a { font-size:15px; }
@media (max-width:420px) { .tabbar .tabs.op a { padding:11px 11px; } .tabbar .tabs.op span { padding:11px 10px; } }
/* Mix page: label beside the mix list; Save / Recall beside the fader card title */
.auxrow { display:flex; align-items:center; justify-content:center; gap:12px; }
.auxrow label { margin:0; flex:none; font-weight:600; }
.auxrow select { flex:0 1 auto; width:auto; min-width:0; max-width:100%; margin:0; padding-right:44px; }  /* as wide as the longest name */
#scene { text-align:center; }
.ftitlerow { display:flex; align-items:center; gap:10px; border-bottom:1px solid #2d3848; margin-bottom:12px; }
.ftitlerow h2 { flex:1; min-width:0; border:0 !important; margin:0; padding:10px 0; text-align:center; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
.quicksave { display:flex; gap:6px; flex:none; }
.quicksave .touch-button { min-height:38px; padding:6px 12px; font-size:15px; width:auto; margin:0; }
/* phones: master label on its own line so the fader gets the full width */
@media (max-width:600px) {
  .strips.master.rows .strip { flex-wrap:wrap; row-gap:4px; }
  .master-card .strips.rows .strip .lbl { width:100%; }
  .strips.master .lbl .num { display:none; }
}
/* "Add to home screen" reminder (Mix page, phones) */
.a2hs { display:flex; align-items:center; gap:8px; margin:0 0 12px; padding:5px 6px 5px 12px; border-radius:10px; background:#1c2533; border:1px solid var(--accent); }
.a2hs-msg { flex:1; min-width:0; font-size:14px; line-height:1.3; }
.a2hs .mini { flex:none; }
.a2hs-steps { margin:8px 0 4px; padding-left:22px; font-size:16px; line-height:1.55; }
)rawliteral";

