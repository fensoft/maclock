#include "plus_network.h"
#include "maclock_app.h"
#include "control_panel_internal.h"

void PlusNetwork::begin(MaclockApp &owner, Preferences *preferences)
{
    app = &owner;
    store = preferences;
    module("variables", &PlusNetwork::variables);
}

void PlusNetwork::module(const char *name, Setting handler)
{
    JsonDocument saved;
    if (store && !deserializeJson(saved, store->getString(name, "").c_str()))
        (this->*handler)(saved, true);

    auto &panel = app->controlPanel();
    const String path = String("/api/plus/") + name;
    maintenance_route(panel, path.c_str(), HTTP_GET, [this, handler, &panel] {
        JsonDocument data;
        if (!(this->*handler)(data, false) || data.overflowed())
            return send_result(panel, false, "Unavailable", 503);
        send_json(panel, data);
    });
    maintenance_route(panel, path.c_str(), HTTP_POST, [this, handler, &panel] {
        const String raw = panel.state().server.arg("json");
        JsonDocument data;
        if (!raw.length() || raw.length() > 3072 || deserializeJson(data, raw) ||
            !data.is<JsonObject>() || !(this->*handler)(data, true))
            return send_result(panel, false, "Invalid settings or storage unavailable", 400);
        send_result(panel, true, "OK");
    });
}

bool PlusNetwork::save(const char *name, const JsonDocument &data)
{
    String raw;
    if (!store || data.overflowed() || !serializeJson(data, raw) || raw.length() != measureJson(data))
        return false;
    return store->getString(name, "") == raw || store->putString(name, raw) == raw.length();
}

bool PlusNetwork::variables(JsonDocument &data, bool write)
{
    auto &mqtt = app->mqtt();
    if (!write)
    {
        auto topics = data["topics"].to<JsonArray>();
        auto values = data["values"].to<JsonArray>();
        for (unsigned i = 0; i < MqttVariables::count; ++i)
        {
            topics.add(mqtt.variables().topics[i]);
            values.add(mqtt.variable(i));
        }
        return true;
    }
    JsonArrayConst topics = data["topics"];
    if (topics.size() != MqttVariables::count) return false;
    MqttVariables next;
    unsigned i = 0;
    for (JsonVariantConst item : topics)
    {
        JsonString topic = item.as<JsonString>();
        if (!MqttVariables::validTopic(topic.c_str()) || topic.size() != strlen(topic.c_str()))
            return false;
        strcpy(next.topics[i++], topic.c_str());
    }
    JsonDocument settings;
    settings["topics"] = topics;
    if (!save("variables", settings)) return false;
    mqtt.setVariables(next);
    return true;
}
