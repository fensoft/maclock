#pragma once
#include <LittleFS.h>
#include "project_contract.h"
#include "project_png.h"

namespace ProjectContract {
// Resolve every variant, not just the weather and module visible at save time.
template<class Check>
bool checkAssets(const JsonDocument &doc, Check check)
{
    for (JsonObjectConst item : doc["objects"].as<JsonArrayConst>()) {
        if (item["type"] != "image") continue;
        const char *name = item["template"] | item["source"] | "";
        if (!strcmp(name, "plugin_{i2c}.png")) {
            for (const char *asset : {"plugin_0x18.png", "plugin_0x38.png",
                    "plugin_0x40.png", "plugin_0x47.png", "plugin_0x68.png"})
                if (!check(asset, item)) return false;
        } else if (const char *key = strstr(name, "{weather_asset}")) {
            for (const char *weather : {"sunny", "cloudy", "rainy"}) {
                char asset[65];
                snprintf(asset, sizeof(asset), "%.*s%s%s", int(key - name), name,
                    weather, key + strlen("{weather_asset}"));
                if (!check(asset, item)) return false;
            }
        } else if (!check(name, item)) return false;
    }
    return true;
}

template<class Exists>
bool hasAssets(const JsonDocument &doc, Exists exists)
{
    return checkAssets(doc, [&](const char *name, JsonObjectConst) { return exists(name); });
}

inline bool ready(const JsonDocument &doc, const String &directory)
{
    return checkAssets(doc, [&](const char *asset, JsonObjectConst item) {
        File file = LittleFS.open((directory + "/" + asset).c_str(), "r");
        if (!file || file.isDirectory() || !file.size()) return false;
        JsonObjectConst sprite = item["sprite"];
        if (sprite.isNull()) return true;
        uint8_t header[24];
        return file.read(header, sizeof(header)) == sizeof(header) &&
               matchesAtlas(header, item["width"].as<unsigned>(), item["height"].as<unsigned>(),
                            sprite["columns"].as<unsigned>(), sprite["delays_ms"].size());
    });
}
}
