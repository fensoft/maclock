#pragma once
#include <ArduinoJson.h>
#include <strings.h>
#include "audio_volume.h"
#include "project_text.h"

namespace ProjectContract {
constexpr size_t MaxBytes = 32768, MaxObjects = 64, MaxTexts = 32, MaxImages = 8;

// Return a stable string, never a pointer into the temporary project document.
inline const char *tapAction(JsonVariantConst value)
{
    static const char *const names[] = {
        "timer", "pomodoro", "agenda", "month", "forecast", "history", "world",
        "countdown", "inbox", "home", "rss", "jukebox", "arcade", "pixel",
        "terminal", "parody", "diagnostic", "alarms"};
    const JsonString action = value.as<JsonString>();
    if (action)
        for (const char *name : names)
            if (action.size() == strlen(name) && !strcmp(action.c_str(), name))
                return name;
    return nullptr;
}

inline bool valid(const JsonDocument &doc, bool loading, size_t bytes,
                  UiLanguage language = AllLanguages)
{
    JsonArrayConst objects = doc["objects"];
    if (!bytes || bytes > MaxBytes || doc.overflowed() ||
        doc["format"] != (loading ? "maclock-loading-screen" : "maclock-clock-face") ||
        doc["version"] != 1 || doc["width"] != 304 || doc["height"] != 224 ||
        objects.isNull() || objects.size() > MaxObjects)
        return false;
    if (loading) {
        const char *sound = doc["sound"] | "";
        if ((!doc["sound"].isNull() && !doc["sound"].is<const char *>()) ||
            (*sound && (*sound != '/' || strstr(sound, "..") || strchr(sound, '\\'))) ||
            (!doc["sound_volume"].isNull() && (!doc["sound_volume"].is<uint8_t>() ||
                !audio_volume_is_level(doc["sound_volume"].as<uint8_t>()))))
            return false;
    }
    size_t texts = 0, images = 0, motions = 0, sprites = 0;
    bool module = false;
    for (JsonObjectConst item : objects) {
        const char *type = item["type"] | "";
        if (!item["tap_action"].isNull() && (loading || !tapAction(item["tap_action"])))
            return false;
        if (!item["animation"].isNull()) {
            JsonObjectConst animation = item["animation"];
            const char *effect = animation["effect"] | "";
            const int period = animation["period_ms"] | 0;
            const int distance = animation["distance"] | 0;
            if (loading || ++motions > 8 ||
                (strcmp(effect, "slide") && strcmp(effect, "float") && strcmp(effect, "bounce")) ||
                !animation["period_ms"].is<int>() || period < 800 || period > 30000 ||
                !animation["distance"].is<int>() || !distance || distance < -100 || distance > 100)
                return false;
        }
        const bool line = !strcmp(type, "line");
        if (!item["x"].is<int16_t>() || !item["y"].is<int16_t>() ||
            !item["width"].is<int16_t>() || !item["height"].is<int16_t>())
            return false;
        int w = item["width"], h = item["height"];
        if (w > 304 || h > 224 || w < (line ? -304 : 0) || h < (line ? -224 : 0))
            return false;
        if (!item["sprite"].isNull()) {
            JsonObjectConst sprite = item["sprite"];
            JsonArrayConst delays = sprite["delays_ms"];
            const size_t columns = sprite["columns"] | 0U;
            const char *atlas = item["template"] | item["source"] | "";
            if (loading || strcmp(type, "image") || ++sprites > 2 || strchr(atlas, '{') ||
                !sprite["columns"].is<unsigned>() || !columns || columns > delays.size() ||
                delays.size() < 2 || delays.size() > 32 || !w || !h)
                return false;
            const size_t rows = (delays.size() + columns - 1) / columns;
            if (w * columns > 2048 || h * rows > 2048 || w * h * columns * rows > 120000)
                return false;
            for (JsonVariantConst delay : delays)
                if (!delay.is<unsigned>() || delay.as<unsigned>() < 100 || delay.as<unsigned>() > 10000)
                    return false;
        }
        if (line || !strcmp(type, "rectangle") || !strcmp(type, "circle")) continue;
        if (!strcmp(type, "text")) {
            if (!loading && ++texts > MaxTexts) return false;
            const JsonObjectConst translations = doc["translations"];
            const JsonArrayConst variants = item["random"];
            const char *source = item["template"] | "";
            if (!loading && variants.size()) {
                for (JsonVariantConst variant : variants)
                    if (!textFits(variant | source, translations, false, language)) return false;
            } else if (!textFits(source, translations, loading, language)) return false;
            const char *font = item["font_family"] | "lv_font_chicago_8";
            if (loading && strcmp(font, "lv_font_chicago_8") && strcmp(font, "lv_font_chicago_24") &&
                strcmp(font, "lv_font_chicago_32") && strcmp(font, "lv_font_chicago_48"))
                return false;
        } else if (!strcmp(type, "image")) {
            const char *asset = item["template"] | item["source"] | "";
            if (loading && !strcmp(item["id"] | "", "module")) {
                if (module || strcmp(asset, "plugin_{i2c}.png") ||
                    !item["next_module_x"].is<int16_t>() || !item["next_module_y"].is<int16_t>() ||
                    objects.size() + 3 > MaxObjects) return false;
                module = true;
                continue;
            }
            const size_t n = strlen(asset);
            if (n <= 4 || n > 64 || strcasecmp(asset + n - 4, ".png") ||
                strspn(asset, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.{}") != n)
                return false;
            if (strpbrk(asset, "{}")) {
                const char *key = strstr(asset, "{weather_asset}");
                if (loading || !key || strpbrk(asset, "{}") != key ||
                    strpbrk(key + strlen("{weather_asset}"), "{}") || ++images > MaxImages)
                    return false;
            }
        } else if (loading || (strcmp(type, "flip") && strcmp(type, "odometer") &&
            strcmp(type, "colon") && strcmp(type, "flip_background") && strcmp(type, "odometer_background")))
            return false;
    }
    return true;
}
}
