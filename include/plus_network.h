#pragma once
#include <ArduinoJson.h>
#include <Preferences.h>
#include "mqtt_dashboard.h"

class MaclockApp;

// All API and MQTT operations run on the application loop.
class PlusNetwork
{
public:
    void begin(MaclockApp &owner, Preferences *preferences);
    const MqttDashboard &dashboard() const { return board; }
    bool send(const DashboardTile &tile, bool on);

private:
    MaclockApp *app = nullptr;
    Preferences *store = nullptr;
    using Setting = bool (PlusNetwork::*)(JsonDocument &, bool);
    void module(const char *name, Setting handler);
    bool save(const char *name, const JsonDocument &data);
    bool variables(JsonDocument &data, bool write);
    MqttDashboard board;
    bool tiles(JsonDocument &data, bool write);
};
