#include "companion.h"
#include "companion_navigation.h"
#include "maclock_app.h"
#include "mqtt_history.h"
#include "pressure_outlook.h"
#include "sound_selector.h"

Companion::Page Companion::pageAt(unsigned index)
{
    // Keep the legacy enum values independent of the user-facing factory order.
    static constexpr Page pages[] = {
        Timers, Focus, Agenda, Month, Outlook, History, World, Countdown, Inbox,
        Dashboard, News, Jukebox, Arcade, Pet, Terminal, Pranks, Checkup
    };
    static_assert(sizeof(pages) / sizeof(pages[0]) == Pages && Pages == companion_navigation::count);
    return index < Pages ? pages[index] : Pages;
}

const char *Companion::pageKey(Page id) const
{
    for (unsigned i = 0; i < Pages; ++i)
        if (pageAt(i) == id) return companion_navigation::keys[i];
    return "";
}

bool Companion::available(const char *key) const
{
    const int index = companion_navigation::indexOf(key);
    return index >= 0 && available(pageAt(index));
}

bool Companion::available(Page id) const
{
    switch (id)
    {
    case News: return network.news(false).items.count || network.news(true).items.count;
    case Agenda: return network.calendar().items.count != 0;
    case Dashboard: return tileCount() != 0;
    case Inbox: return app.mqtt().history().size() != 0;
    case History: return companion_navigation::hasCurve(history);
    case Outlook:
        return outlook(history, app.weather().type() == WeatherSensorType::Bmp5xx).state
            >= PressureOutlook::Falling;
    case World: return app.rtc().valid() && world["cities"].as<JsonArrayConst>().size();
    case Countdown: return app.rtc().valid() && deadline(countdown["target"] | "");
    case Jukebox: return trackCount() != 0;
    case Month: return app.rtc().valid();
    case Timers: case Focus: case Arcade: case Pet:
    case Terminal: case Pranks: case Checkup: return true;
    default: return false;
    }
}

unsigned Companion::sequence(Page *out, bool all) const
{
    uint32_t usable = 0;
    for (unsigned i = 0; i < Pages; ++i)
        if (available(pageAt(i))) usable |= 1U << i;
    uint8_t indexes[Pages];
    const unsigned size = companion_navigation::orderedIndexes(
        indexes, navigation["order"].as<JsonArrayConst>(),
        navigation["favorites"].as<JsonArrayConst>(), all, usable);
    for (unsigned i = 0; i < size; ++i) out[i] = pageAt(indexes[i]);
    return size;
}

unsigned Companion::tileCount() const
{
    const DashboardTile *tiles[MqttDashboard::capacity];
    if (!app.mqtt().brokerOnline()) return 0;
    return companion_navigation::usableTiles(network.dashboard(), app.mqtt().variables(), tiles);
}

const DashboardTile *Companion::tileAt(unsigned index) const
{
    const DashboardTile *tiles[MqttDashboard::capacity];
    if (!app.mqtt().brokerOnline()) return nullptr;
    const unsigned size = companion_navigation::usableTiles(network.dashboard(), app.mqtt().variables(), tiles);
    return index < size ? tiles[index] : nullptr;
}

namespace
{
// A configured playlist may outlive downloaded files. Keep the saved list
// intact and expose compact playback indices in its original order.
size_t playableTracks(JsonArrayConst playlist, const char **out)
{
    const size_t total = SoundSelector::count();
    size_t n = 0;
    if (!playlist.size())
    {
        for (size_t i = 0; i < total; ++i)
            if (const char *path = SoundSelector::playablePathAt(i)) out[n++] = path;
    }
    else
    {
        for (const char *wanted : playlist)
        {
            if (n == SOUND_SELECTOR_MAX_FILES) break;
            if (!wanted) continue;
            for (size_t i = 0; i < total; ++i)
            {
                const char *path = SoundSelector::playablePathAt(i);
                if (!path || strcmp(wanted, path)) continue;
                out[n++] = path;
                break;
            }
        }
    }
    return n;
}
}

size_t Companion::trackCount() const
{
    const char *tracks[SOUND_SELECTOR_MAX_FILES];
    return playableTracks(jukebox["tracks"], tracks);
}

const char *Companion::trackAt(size_t index) const
{
    const char *tracks[SOUND_SELECTOR_MAX_FILES];
    const size_t size = playableTracks(jukebox["tracks"], tracks);
    return index < size ? tracks[index] : nullptr;
}
