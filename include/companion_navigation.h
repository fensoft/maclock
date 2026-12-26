#pragma once
#include "mqtt_dashboard.h"
#include "weather_history.h"

namespace companion_navigation
{
// Stable settings keys, in factory order. Never persist numeric Page values.
constexpr const char *const keys[] = {
    "timer", "pomodoro", "agenda", "month", "forecast", "history", "world",
    "countdown", "inbox", "home", "rss", "jukebox", "arcade", "pixel",
    "terminal", "parody", "diagnostic"
};
constexpr unsigned count = sizeof(keys) / sizeof(keys[0]);
static_assert(count <= 32, "Navigation masks are 32-bit");

inline int indexOf(const char *key)
{
    if (key)
        for (unsigned i = 0; i < count; ++i)
            if (!strcmp(keys[i], key)) return i;
    return -1;
}

inline uint32_t keyMask(const char *key)
{
    const int index = indexOf(key);
    return index < 0 ? 0 : 1U << index;
}

template<typename Order, typename Favorites>
unsigned orderedIndexes(uint8_t *out, const Order &order, const Favorites &favorites,
                        bool all, uint32_t available)
{
    uint32_t selected = 0;
    for (const char *key : favorites) selected |= keyMask(key);
    if (!all && (selected & available)) available &= selected;

    unsigned n = 0;
    auto append = [&](int index) {
        if (index < 0 || !(available & (1U << index))) return;
        out[n++] = index;
        available &= ~(1U << index);
    };
    for (const char *key : order) append(indexOf(key));
    // Include new apps missing from an older order, without duplicating any.
    for (unsigned i = 0; i < count; ++i) append(i);
    return n;
}

inline bool hasCurve(const WeatherHistory &history)
{
    bool previous = false;
    for (unsigned i = 0; i < history.size(); ++i)
    {
        const bool valid = history.ago(i).valid();
        if (previous && valid) return true;
        previous = valid;
    }
    return false;
}

inline unsigned usableTiles(const MqttDashboard &board, const MqttVariables &variables,
                            const DashboardTile **out)
{
    unsigned n = 0;
    for (unsigned i = 0; i < board.count; ++i)
    {
        const auto &tile = board.tiles[i];
        if (!tile.slot || tile.slot > MqttVariables::count) continue;
        const char *value = variables.values[tile.slot - 1];
        if (value[strspn(value, " ")]) out[n++] = &tile;
    }
    return n;
}
} // namespace companion_navigation
