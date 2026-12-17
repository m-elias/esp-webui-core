// Minimal example — the names that make this firmware "this project".
#pragma once

#define APP_NAME            "WebUI Example"
#define APP_BANNER          "esp-webui-core example"   // serial start-up banner
#define APP_HOSTNAME        "webui-example"            // default <name>.local
#define APP_HOTSPOT_PREFIX  "WebUI-"                   // + last 4 hex digits of the MAC
#define APP_FW_MARKER       "WEBUI-EXAMPLE-FW"         // must be in every firmware image
#define APP_COOKIE          "webuiex"                  // sign-in cookie name

#define WEBUI_TABS "[['/','Status','Status'],['/settings','Settings','Settings'],['/network','Network','Net'],['/update','Update','Update']]"
