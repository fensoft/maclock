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
    module("webhooks", &PlusNetwork::hooks);
    module("calendar", &PlusNetwork::calendarSettings);
    module("rss", &PlusNetwork::rssSettings);
    module("rss2", &PlusNetwork::secondRssSettings);
    auto &panel = app->controlPanel();
    for (auto *key : {"insert", "remove"})
    {
        const String path = String("/api/plus/webhooks/") + key;
        maintenance_route(panel, path.c_str(), HTTP_POST, [this, &panel, key] {
            if (!enqueue(!strcmp(key, "insert"), millis()))
                return send_result(panel, false, "Not configured or busy", 400);
            send_result(panel, true, "OK");
        });
    }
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

bool PlusNetwork::hooks(JsonDocument &data, bool write)
{
    if (!write)
    {
        data["insert"] = "";
        data["remove"] = "";
        data["insertSet"] = !hookUrl[0].isEmpty();
        data["removeSet"] = !hookUrl[1].isEmpty();
        data["insertStatus"] = hookStatus[0];
        data["removeStatus"] = hookStatus[1];
        return true;
    }
    String next[2];
    JsonDocument settings;
    for (unsigned i = 0; i < 2; ++i)
    {
        const char *key = i ? "remove" : "insert";
        const bool clear = data[i ? "clearRemove" : "clearInsert"] | false;
        JsonString url = data[key].as<JsonString>();
        if (!url.c_str() || url.size() != strlen(url.c_str()) ||
            (url.size() && (clear || !PlusHttp::validUrl(url.c_str())))) return false;
        next[i] = clear ? "" : url.size() ? url.c_str() : hookUrl[i].c_str();
        settings[key] = next[i];
    }
    if (!save("webhooks", settings)) return false;
    for (unsigned i = 0; i < 2; ++i)
    {
        if (hookUrl[i] != next[i])
        {
            hookUrl[i] = next[i];
            hookStatus[i] = 0;
            ++generation[i];
        }
    }
    return true;
}

bool PlusNetwork::enqueue(bool inserted, uint32_t now)
{
    const unsigned i = inserted ? 0 : 1;
    if (hookUrl[i].isEmpty()) return false;
    if (pendingCount == 4) { hookStatus[i] = -1; return false; }
    pending[(pendingHead + pendingCount++) % 4] = {now, generation[i], i};
    return true;
}

void PlusNetwork::tick(uint32_t now, bool available)
{
    if (active)
    {
        if (!http.complete()) return;
        if (fetching) finishFeed();
        else if (current.generation == generation[current.index])
            hookStatus[current.index] = http.status();
        active = false;
    }
    if (available && agenda.items.count && now - lastPrune >= 30000)
    {
        lastPrune = now;
        const auto epoch = app->rtc().now().unixtime();
        if (app->rtc().valid())
        {
            unsigned kept = 0;
            auto &items = agenda.items;
            for (unsigned i = 0; i < items.count; ++i)
                if (items.rows[i].end > epoch) items.rows[kept++] = items.rows[i];
            items.count = kept;
        }
    }
    if (!available || (!pendingCount && !agenda.due(now) &&
        !headlines[0].due(now) && !headlines[1].due(now))) return;
    if ((!app->isLocal() && !app->wifi().snapshot().canUseServices()) ||
        app->controlPanel().backgroundNetworkActive() || app->updates().networkOperationActive() ||
        ConfigurationArchive::recoveryPending()) return;

    if (!pendingCount)
    {
        if (agenda.due(now))
        {
            const auto time = app->rtc().now();
            if (app->rtc().valid()) startFeed(agenda, readCalendar, now, time.unixtime());
            else { agenda.status = -3; agenda.checked = now - 1770000; }
        }
        else
        {
            auto &feed = headlines[headlines[0].due(now) ? 0 : 1];
            startFeed(feed, readHeadlines, now, 0);
        }
        return;
    }

    current = pending[pendingHead];
    pendingHead = (pendingHead + 1) % 4;
    --pendingCount;
    unsigned i = current.index;
    if (current.generation != generation[i]) return;
    active = now - current.time < 15000 &&
        http.start(hookUrl[i], i ? R"({"event":"remove"})" : R"({"event":"insert"})");
    hookStatus[i] = active ? 0 : -1;
}

bool PlusNetwork::calendarSettings(JsonDocument &data, bool write)
{
    return feedSettings("calendar", agenda, data, write);
}

bool PlusNetwork::rssSettings(JsonDocument &data, bool write)
{
    return feedSettings("rss", headlines[0], data, write);
}

bool PlusNetwork::secondRssSettings(JsonDocument &data, bool write)
{
    return feedSettings("rss2", headlines[1], data, write);
}

bool PlusNetwork::feedSettings(const char *name, Feed &feed, JsonDocument &data, bool write)
{
    if (!write)
    {
        data["url"] = "";
        data["configured"] = !feed.url.isEmpty();
        if (&feed == &agenda) data["offset"] = feed.offset;
        data["status"] = feed.status;
        auto items = data["items"].to<JsonArray>();
        for (unsigned i = 0; i < feed.items.count; ++i)
        {
            const auto &row = feed.items.rows[i];
            auto item = items.add<JsonObject>();
            item["title"] = row.title;
            item["detail"] = row.detail;
        }
        return true;
    }
    const JsonString url = data["url"].as<JsonString>();
    const bool clear = data["clear"] | false;
    if (!url.c_str() || url.size() != strlen(url.c_str()) ||
        (url.size() && (clear || !PlusHttp::validUrl(url.c_str()))) ||
        (&feed == &agenda && (!data["offset"].is<int>() || data["offset"].as<int>() < -720 || data["offset"].as<int>() > 840)))
        return false;
    const String next = clear ? "" : url.size() ? url.c_str() : feed.url.c_str();
    const int offset = &feed == &agenda ? data["offset"].as<int>() : 0;
    JsonDocument settings;
    settings["url"] = next;
    if (&feed == &agenda) settings["offset"] = offset;
    if (!save(name, settings)) return false;
    if (feed.url != next || feed.offset != offset)
    {
        feed.url = next;
        feed.offset = offset;
        feed.items.count = 0;
        feed.status = 0;
        ++feed.version;
        feed.checked = 0;
    }
    return true;
}

void PlusNetwork::startFeed(Feed &feed, FeedReader reader, uint32_t now, uint32_t epoch)
{
    feed.checked = now ? now : 1;
    current.generation = feed.version;
    active = http.start(feed.url, nullptr, reader, epoch, feed.offset);
    if (active) fetching = &feed;
    else feed.status = -1;
}

void PlusNetwork::finishFeed()
{
    auto &feed = *fetching;
    fetching = nullptr;
    if (current.generation != feed.version) return;
    feed.status = http.status();
    if (feed.status != 200) return; // keep the last good rows on transient errors
    feed.items = http.rows();
    for (unsigned i = 0; i < feed.items.count; ++i)
    {
        auto &row = feed.items.rows[i];
        if (!row.start) continue;
        const DateTime date(row.start);
        snprintf(row.detail, sizeof(row.detail), "%04u-%02u-%02u %02u:%02u",
            unsigned(date.year()), unsigned(date.month()), unsigned(date.day()),
            unsigned(date.hour()), unsigned(date.minute()));
        if (row.allDay) row.detail[10] = 0;
    }
}
