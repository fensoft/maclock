#include "plus_network.h"
#include "mqtt_history.h"
#include "maclock_app.h"
#include "control_panel_internal.h"

void PlusNetwork::begin(MaclockApp &owner, Preferences *preferences)
{
    app = &owner;
    store = preferences;
    module("variables", &PlusNetwork::variables);
    module("dashboard", &PlusNetwork::tiles);
    auto &panel = app->controlPanel();
    maintenance_route(panel, "/api/plus/dashboard/switch", HTTP_POST, [this, &panel] {
        JsonDocument data;
        const String raw = panel.state().server.arg("json");
        DashboardTile requested;
        if (raw.length() > 512 || deserializeJson(data, raw) || data.size() != 4 ||
            !data["on"].is<bool>() || !data["slot"].is<unsigned>() ||
            !requested.assign(data["name"] | "", data["slot"].as<unsigned>(), data["command"] | "") ||
            !send(requested, data["on"].as<bool>()))
            return send_result(panel, false, "Offline or unknown tile", 400);
        send_result(panel, true, "OK");
    });
    maintenance_route(panel, "/api/plus/notifications", HTTP_GET, [this, &panel] {
        const auto &history = app->mqtt().history();
        JsonDocument data;
        auto items = data["items"].to<JsonArray>();
        for (unsigned i = 0; i < history.size(); ++i)
        {
            const auto &entry = *history.at(i);
            auto item = items.add<JsonObject>();
            item["title"] = entry.message.title;
            item["message"] = entry.message.message;
            item["serial"] = entry.serial;
            item["high"] = entry.message.high;
            item["read"] = entry.read;
        }
        data["unread"] = history.unread();
        send_json(panel, data);
    });
    maintenance_route(panel, "/api/plus/notifications/read", HTTP_POST, [this, &panel] {
        JsonDocument data;
        const String raw = panel.state().server.arg("json");
        if (raw.length() > 64 || deserializeJson(data, raw) || !data["serial"].is<uint32_t>() ||
            !app->mqtt().history().mark(data["serial"].as<uint32_t>()))
            return send_result(panel, false, "Unknown message", 400);
        send_result(panel, true, "OK");
    });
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

bool PlusNetwork::send(const DashboardTile &requested, bool on)
{
    // Never use a caller-supplied publish topic. The whole card must still
    // match a saved tile, even if a different browser edited the dashboard.
    for (unsigned i = 0; i < board.count; ++i)
    {
        const auto &tile = board.tiles[i];
        if (tile.matches(requested.name, requested.slot, requested.command))
            return app->mqtt().sendSwitch(tile.command, on);
    }
    return false;
}

bool PlusNetwork::tiles(JsonDocument &data, bool write)
{
    if (!write)
    {
        auto list = data["tiles"].to<JsonArray>();
        for (unsigned i = 0; i < board.count; ++i)
        {
            const auto &tile = board.tiles[i];
            auto item = list.add<JsonObject>();
            item["name"] = tile.name;
            item["slot"] = tile.slot;
            item["command"] = tile.command;
        }
        data["saved"] = list;
        data["online"] = app->mqtt().brokerOnline();
        auto values = data["values"].to<JsonArray>();
        for (unsigned i = 0; i < MqttVariables::count; ++i)
            values.add(app->mqtt().variable(i));
        return true;
    }
    JsonArrayConst list = data["tiles"];
    if (list.isNull() || list.size() > MqttDashboard::capacity) return false;
    MqttDashboard next;
    for (JsonObjectConst item : list)
    {
        if (item.size() != 3 || !item["slot"].is<unsigned>() || !item["command"].is<const char *>() ||
            !next.tiles[next.count].assign(item["name"] | "", item["slot"].as<unsigned>(), item["command"] | ""))
            return false;
        ++next.count;
    }
    JsonDocument settings;
    settings["tiles"] = list;
    if (!save("dashboard", settings)) return false;
    board = next;
    return true;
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
