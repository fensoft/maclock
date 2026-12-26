#pragma once
#include "mqtt_variables.h"

struct DashboardTile
{
    char name[25] = {};
    char command[80] = {};
    unsigned slot = 0; // 1-based, like the face placeholder

    bool assign(const char *label, unsigned number, const char *topic)
    {
        if (!label || !*label || strlen(label) >= sizeof(name) || strpbrk(label, "\r\n") ||
            !number || number > MqttVariables::count || !MqttVariables::validTopic(topic))
            return false;
        strcpy(name, label);
        strcpy(command, topic);
        slot = number;
        return true;
    }

    bool matches(const char *label, unsigned number, const char *topic) const
    {
        return slot == number && !strcmp(name, label) && !strcmp(command, topic);
    }
};

struct MqttDashboard
{
    static constexpr unsigned capacity = 4;
    DashboardTile tiles[capacity];
    unsigned count = 0;
};
