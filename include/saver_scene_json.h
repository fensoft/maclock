#pragma once

#include "saver_scene.h"
#include <ArduinoJson.h>
#include <cstring>

namespace saver_scene
{
inline void write(JsonObject object, const SaverScene &scene)
{
    object["background"] = scene.background;
    JsonArray layers = object["layers"].to<JsonArray>();
    for (uint8_t i = 0; i < scene.count; ++i)
    {
        const SaverLayer &layer = scene.layers[i];
        JsonObject item = layers.add<JsonObject>();
        item["kind"] = static_cast<uint8_t>(layer.kind);
        item["motion"] = static_cast<uint8_t>(layer.motion);
        item["x"] = layer.x;
        item["y"] = layer.y;
        item["speed"] = layer.speed;
        item["size"] = layer.size;
        item["color"] = layer.color;
        item["text"] = layer.text;
    }
}

inline bool readColor(JsonVariantConst value, char (&color)[8])
{
    const JsonString text = value.as<JsonString>();
    if (text.size() != 7 || text.c_str()[0] != '#' ||
        strspn(text.c_str() + 1, "0123456789abcdefABCDEF") != 6)
        return false;
    memcpy(color, text.c_str(), sizeof(color));
    return true;
}

inline bool read(JsonVariantConst object, SaverScene &out)
{
    SaverScene scene;
    const auto layers = object["layers"].as<JsonArrayConst>();
    if (!readColor(object["background"], scene.background) ||
        layers.size() == 0 || layers.size() > SaverScene::capacity)
        return false;
    scene.count = 0;
    for (JsonVariantConst item : layers)
    {
        SaverLayer &layer = scene.layers[scene.count++];
        const JsonString text = item["text"].as<JsonString>();
        if (!item["kind"].is<uint8_t>() || item["kind"].as<uint8_t>() > 3 ||
            !item["motion"].is<uint8_t>() || item["motion"].as<uint8_t>() > 3 ||
            !item["x"].is<uint8_t>() || item["x"].as<uint8_t>() > 100 ||
            !item["y"].is<uint8_t>() || item["y"].as<uint8_t>() > 100 ||
            !item["size"].is<uint8_t>() || item["size"].as<uint8_t>() > 2 ||
            !item["speed"].is<uint8_t>() || item["speed"].as<uint8_t>() < 1 ||
            item["speed"].as<uint8_t>() > 100 ||
            !readColor(item["color"], layer.color) || text.isNull() ||
            text.size() >= sizeof(layer.text))
            return false;
        for (size_t j = 0; j < text.size(); ++j)
            if (static_cast<uint8_t>(text.c_str()[j]) < 32)
                return false;
        memcpy(layer.text, text.c_str(), text.size() + 1);
        layer.kind = static_cast<SaverKind>(item["kind"].as<uint8_t>());
        layer.motion = static_cast<SaverMotion>(item["motion"].as<uint8_t>());
        layer.x = item["x"];
        layer.y = item["y"];
        layer.size = item["size"];
        layer.speed = item["speed"];
    }
    out = scene;
    return true;
}

inline bool parse(const char *json, SaverScene &scene)
{
    JsonDocument document;
    return json && strlen(json) <= 2048 &&
        !deserializeJson(document, json, DeserializationOption::NestingLimit(4)) &&
        read(document.as<JsonVariantConst>(), scene);
}
} // namespace saver_scene
