// esp-webui-core — other sign-in accounts besides the admin (optional).
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The admin is built in. A project with more accounts (the M-400 soundboard's
// musicians) implements these in its own code; without them there is only the admin
// (accounts_none.cpp provides "no accounts" as weak defaults).
#pragma once
#include <Arduino.h>

namespace users {

constexpr int MAX = 24;                         // account slots (sign-in counters, sessions)

int    find(const String &name);                // slot, or -1
String check(const String &name, const String &pw, int &slotOut);   // "" = signed in
bool   valid(int slot, uint16_t gen);           // still exists, turned on, same generation
uint16_t generation(int slot);                  // changes when renamed, reset or turned off
String namesJson();                             // names for the sign-in list: ["Ann","Bob"]
// WEBUI_SIGNIN_BY_PASSWORD: the account with this password ("" = signed in, slotOut set).
String checkByPassword(const String &pw, int &slotOut);

}  // namespace users
