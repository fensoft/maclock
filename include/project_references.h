#pragma once
#include <LittleFS.h>
#include "project_contract.h"

namespace ProjectContract {
// Resolve every variant, not just the weather and module visible at save time.
template<class Exists>
bool hasAssets(const JsonDocument &doc, Exists exists)
{
    for (JsonObjectConst item : doc["objects"].as<JsonArrayConst>()) {
        if (item["type"] != "image") continue;
        const char *name = item["template"] | item["source"] | "";
        if (!strcmp(name, "plugin_{i2c}.png")) {
            for (const char *asset : {"plugin_0x18.png", "plugin_0x38.png",
                    "plugin_0x40.png", "plugin_0x47.png", "plugin_0x68.png"})
                if (!exists(asset)) return false;
        } else if (const char *key = strstr(name, "{weather_asset}")) {
            for (const char *weather : {"sunny", "cloudy", "rainy"}) {
                char asset[65];
                snprintf(asset, sizeof(asset), "%.*s%s%s", int(key - name), name,
                    weather, key + strlen("{weather_asset}"));
                if (!exists(asset)) return false;
            }
        } else if (!exists(name)) return false;
    }
    return true;
}

inline bool ready(const JsonDocument &doc, const String &directory)
{
    return hasAssets(doc, [&](const char *asset) {
        File file = LittleFS.open((directory + "/" + asset).c_str(), "r");
        return file && !file.isDirectory() && file.size();
    });
}
}
