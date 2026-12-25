#include "companion.h"
#include "maclock_app.h"
#include "control_panel_internal.h"
#include <cstring>

namespace
{
bool validAction(const char *name)
{
    return !strcmp(name, "none") || !strcmp(name, "sound") ||
           !strcmp(name, "timer") || !strcmp(name, "saver");
}

bool validRules(const JsonDocument &data)
{
    return data.size() == 3 && validAction(data["insert"] | "") &&
           validAction(data["remove"] | "") && data["minutes"].is<uint16_t>() &&
           data["minutes"] >= 1 && data["minutes"] <= 1440;
}
}

void Companion::begin()
{
    writable = store.begin("maclock-plus", false);
    if (!writable || deserializeJson(rules, store.getString("floppy", "").c_str()) || !validRules(rules))
        deserializeJson(rules, R"({"insert":"none","remove":"none","minutes":5})");

    auto &server = app.controlPanel().state().server;
    auto module = [this, &server](const char *key) {
        const String path = String("/api/plus/") + key;
        auto serve = [this, &server, key](bool write) {
            JsonDocument data;
            if (write)
            {
                const String raw = server.arg("json");
                if (!raw.length() || raw.length() > 2048 || deserializeJson(data, raw) ||
                    !data.is<JsonObject>())
                    return send_result(app.controlPanel(), false, "Invalid JSON", 400);
            }
            if (!configure(key, data, write))
                return send_result(app.controlPanel(), false, "Invalid settings or storage unavailable", 400);
            if (write) send_result(app.controlPanel(), true, "OK");
            else send_json(app.controlPanel(), data);
        };
        server.on(path.c_str(), HTTP_GET, [serve] { serve(false); });
        server.on(path.c_str(), HTTP_POST, [serve] { serve(true); });
    };
    module("floppy");
}

bool Companion::save(const char *key, const JsonDocument &data)
{
    String raw;
    if (!writable || data.overflowed() || !serializeJson(data, raw)) return false;
    return store.getString(key, "") == raw || store.putString(key, raw) == raw.length();
}

bool Companion::configure(const String &key, JsonDocument &data, bool write)
{
    if (key == "floppy")
    {
        if (!write) data.set(rules);
        else
        {
            if (!validRules(data) || !save("floppy", data)) return false;
            rules.set(data);
        }
        return true;
    }
    return false;
}

void Companion::action(const char *name)
{
    if (!strcmp(name, "timer") && !app.timer().active())
        app.timer().start(rules["minutes"].as<uint16_t>());
    if (!strcmp(name, "sound"))
        app.audio().play(app.localFloppyPath(), app.localFloppyVolume());
    if (!strcmp(name, "saver"))
        app.setMqttScreensaver(static_cast<uint8_t>(app.settings().screensaver_mode), true);
}

void Companion::tick(uint32_t now, bool floppy, bool available)
{
    if (sensor.changedTo(now, floppy, available))
        action(rules[floppy ? "insert" : "remove"] | "none");
}
