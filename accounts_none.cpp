// esp-webui-core — "admin only": used unless the project has its own accounts.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "accounts.h"

namespace users {

__attribute__((weak)) int find(const String &) { return -1; }
__attribute__((weak)) String check(const String &, const String &, int &slotOut) { slotOut = -1; return "Wrong password."; }
__attribute__((weak)) bool valid(int, uint16_t) { return false; }
__attribute__((weak)) uint16_t generation(int) { return 0; }
__attribute__((weak)) String namesJson() { return "[]"; }
__attribute__((weak)) String checkByPassword(const String &, int &slotOut) { slotOut = -1; return "Wrong password."; }

}  // namespace users
