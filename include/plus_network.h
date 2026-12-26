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
    String hookUrl[2];
    int hookStatus[2] = {};
    uint32_t generation[2] = {};
    struct Job { uint32_t time, generation; unsigned index; };
    Job pending[4], current{};
    unsigned pendingHead = 0, pendingCount = 0;
    PlusHttp http;
    bool active = false;
};
