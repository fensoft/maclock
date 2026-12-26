#pragma once
#include <cstring>

// The transport inbox accepts topics shorter than 80 bytes. Keep subscriptions
// exact, outside the clock's own control namespace and free of shared filters.
struct MqttVariables
{
    static constexpr unsigned count = 6;
    char topics[count][80] = {};
    char values[count][49] = {};

    static bool validTopic(const char *topic)
    {
        if (!topic || strlen(topic) >= 80 || *topic == '$' || strpbrk(topic, "+#") ||
            !strncmp(topic, "maclock/", 8) || !strcmp(topic, "homeassistant/status"))
            return false;
        for (; *topic; ++topic)
            if (*topic < 32 || *topic > 126) return false;
        return true;
    }

    void update(const char *topic, const char *payload, size_t length)
    {
        bool valid = length && length < sizeof(values[0]);
        for (size_t i = 0; valid && i < length; ++i)
            valid = payload[i] >= 32 && payload[i] <= 126;
        for (unsigned i = 0; i < count; ++i)
            if (topics[i][0] && !strcmp(topics[i], topic))
            {
                if (valid) memcpy(values[i], payload, length);
                values[i][valid ? length : 0] = 0;
            }
    }

    const char *value(unsigned slot) const
    {
        return slot < count && values[slot][0] ? values[slot] : "--";
    }
};
