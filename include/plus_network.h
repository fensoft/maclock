#pragma once
#include <ArduinoJson.h>
#include <Preferences.h>
#include "mqtt_dashboard.h"
#include "plus_http.h"

class MaclockApp;

// All API and MQTT operations run on the application loop.
class PlusNetwork
{
public:
    struct Feed
    {
        String url;
        int offset = 0, status = 0;
        uint32_t version = 0, checked = 0;
        FeedRows items;
        bool due(uint32_t now) const { return url.length() && (!checked || now - checked >= 1800000); }
    };
    const Feed &calendar() const { return agenda; }
    const Feed &news(bool second) const { return headlines[second ? 1 : 0]; }
    void begin(MaclockApp &owner, Preferences *preferences);
    const MqttDashboard &dashboard() const { return board; }
    bool send(const DashboardTile &tile, bool on);
    bool enqueue(bool inserted, uint32_t now);
    void tick(uint32_t now, bool available);
    bool busy() const { return active; }

private:
    MaclockApp *app = nullptr;
    Preferences *store = nullptr;
    using Setting = bool (PlusNetwork::*)(JsonDocument &, bool);
    void module(const char *name, Setting handler);
    bool save(const char *name, const JsonDocument &data);
    bool variables(JsonDocument &data, bool write);
    MqttDashboard board;
    bool tiles(JsonDocument &data, bool write);
    bool hooks(JsonDocument &data, bool write);
    Feed agenda;
    Feed headlines[2];
    bool rssSettings(JsonDocument &data, bool write);
    bool secondRssSettings(JsonDocument &data, bool write);
    uint32_t lastPrune = 0;
    bool calendarSettings(JsonDocument &data, bool write);
    bool feedSettings(const char *name, Feed &feed, JsonDocument &data, bool write);
    void startFeed(Feed &feed, FeedReader reader, uint32_t now, uint32_t epoch);
    void finishFeed();
    Feed *fetching = nullptr;
    String hookUrl[2];
    int hookStatus[2] = {};
    uint32_t generation[2] = {};
    struct Job { uint32_t time, generation; unsigned index; };
    Job pending[4], current{};
    unsigned pendingHead = 0, pendingCount = 0;
    PlusHttp http;
    bool active = false;
};
