#include "companion.h"
#include "companion_navigation.h"
#include "maclock_app.h"
#include "control_panel_internal.h"
#include "project_file.h"
#include <algorithm>
#include <cstring>
#include <utility>

#include "palette.h"
#include "pressure_outlook.h"
#include "sound_selector.h"
namespace
{
bool validAction(const char *name)
{
    return !strcmp(name, "none") || !strcmp(name, "sound") ||
           !strcmp(name, "timer") || !strcmp(name, "saver");
}

bool isJukeboxTrack(JsonVariantConst item)
{
    const JsonString name = item.as<JsonString>();
    if (!name || name.size() != strlen(name.c_str())) return false;
    for (size_t i = 0; i < SoundSelector::count(); ++i)
    {
        const char *path = SoundSelector::jukeboxPathAt(i);
        if (path && !strcmp(path, name.c_str())) return true;
    }
    return false;
}

bool validRules(const JsonDocument &data)
{
    return data.size() == 3 && validAction(data["insert"] | "") &&
           validAction(data["remove"] | "") && data["minutes"].is<uint16_t>() &&
           data["minutes"] >= 1 && data["minutes"] <= 1440;
}

bool validWorld(const JsonDocument &data)
{
    JsonArrayConst cities = data["cities"];
    if (cities.isNull() || cities.size() > 4) return false;
    for (auto city : cities)
    {
        const char *name = city["name"] | "";
        if (!*name || strlen(name) > 24 || strpbrk(name, "\r\n") ||
            !city["offset"].is<int>() || city["offset"].as<int>() < -1560 || city["offset"].as<int>() > 1560)
            return false;
    }
    return true;
}

bool validPageList(JsonArrayConst pages)
{
    if (pages.isNull() || pages.size() > companion_navigation::count) return false;
    bool seen[companion_navigation::count] = {};
    for (auto item : pages)
    {
        const char *key = item | "";
        const int index = companion_navigation::indexOf(key);
        if (index < 0 || seen[index] || item.as<JsonString>().size() != strlen(key)) return false;
        seen[index] = true;
    }
    return true;
}

bool validNavigation(const JsonDocument &data)
{
    return data.size() == 5 && data["order"].size() == companion_navigation::count &&
           validPageList(data["order"]) && validPageList(data["favorites"]) &&
           data["timeout"].is<uint16_t>() && data["timeout"] <= 3600 &&
           data["overlay"].is<uint8_t>() && data["overlay"] >= 1 && data["overlay"] <= 30 &&
           data["rotary"].is<bool>();
}

void defaultNavigation(JsonDocument &data, uint32_t removed)
{
    // Bits in old deskTrash values refer to the original desktop's page enum.
    static constexpr const char *legacy[] = {
        "rss", "agenda", "home", "inbox", "pomodoro", "world", "countdown", "arcade",
        "pixel", "terminal", "parody", "jukebox", "diagnostic", "month", "history", "forecast"
    };
    data.clear();
    auto order = data["order"].to<JsonArray>();
    auto favorites = data["favorites"].to<JsonArray>();
    for (const char *key : companion_navigation::keys)
    {
        order.add(key);
        bool hidden = false;
        for (size_t i = 0; i < sizeof(legacy) / sizeof(*legacy); ++i)
            if ((removed & (1UL << i)) && !strcmp(legacy[i], key)) hidden = true;
        if (!hidden) favorites.add(key);
    }
    data["timeout"] = 120;
    data["overlay"] = 3;
    data["rotary"] = true;
}
}

void Companion::begin()
{
    writable = store.begin("maclock-plus", false);
    if (!writable || deserializeJson(navigation, store.getString("navigation", "").c_str()) ||
        !validNavigation(navigation))
        defaultNavigation(navigation, writable ? store.getInt("deskTrash", 0) : 0);
    if (!writable || deserializeJson(rules, store.getString("floppy", "").c_str()) || !validRules(rules))
        deserializeJson(rules, R"({"insert":"none","remove":"none","minutes":5})");

    if (!writable || deserializeJson(rotation, store.getString("rotation", "").c_str()))
        deserializeJson(rotation, R"({"mode":"off","minutes":30,"faces":[]})");
    JsonDocument cycle;
    if (writable && !deserializeJson(cycle, store.getString("pomodoro", "").c_str()))
    {
        focus.focus = cycle["focus"] | 25;
        focus.rest = cycle["rest"] | 5;
        focus.goal = cycle["goal"] | 4;
        if (!focus.focus || !focus.rest || !focus.goal) focus = {};
        focus.reset();
    }
    if (!writable || deserializeJson(world, store.getString("world", "").c_str()) || !validWorld(world))
        deserializeJson(world, R"({"cities":[]})");
    if (!writable || deserializeJson(countdown, store.getString("countdown", "").c_str()))
        deserializeJson(countdown, R"({"title":"","target":""})");
    if (!writable || deserializeJson(theme, store.getString("theme", "").c_str()))
        deserializeJson(theme, R"({"mode":"classic"})");
    if (!writable || deserializeJson(jukebox, store.getString("jukebox", "").c_str()))
        deserializeJson(jukebox, R"({"tracks":[],"volume":40})");
    // Older versions accepted system sounds. Drop stale entries in memory only;
    // never rewrite preferences during boot or move the user's files.
    auto tracks = jukebox["tracks"].as<JsonArray>();
    for (size_t i = tracks.size(); i > 0; --i)
        if (!isJukeboxTrack(tracks[i-1])) tracks.remove(i-1);
    auto &server = app.controlPanel().state().server;
    auto module = [this, &server](const char *key) {
        const String path = String("/api/plus/") + key;
        auto serve = [this, &server, key](bool write) {
            JsonDocument data;
            if (write)
            {
                const String raw = server.arg("json");
                if (!raw.length() || raw.length() > 2048 || deserializeJson(data, raw) ||
                    !data.is<JsonObject>())
                    return send_result(app.controlPanel(), false, "Invalid JSON", 400);
            }
            if (!configure(key, data, write))
                return send_result(app.controlPanel(), false, "Invalid settings or storage unavailable", 400);
            if (write) send_result(app.controlPanel(), true, "OK");
            else send_json(app.controlPanel(), data);
        };
        server.on(path.c_str(), HTTP_GET, [serve] { serve(false); });
        server.on(path.c_str(), HTTP_POST, [serve] { serve(true); });
    };
    server.on("/api/plus/history", HTTP_GET, [this] {
        JsonDocument response;
        const bool pressure = app.weather().type() == WeatherSensorType::Bmp5xx;
        response["pressure"] = pressure;
        const auto trend = outlook(history, pressure);
        static const char *const names[] = {"unavailable", "learning", "falling", "stable", "rising"};
        response["trend"] = names[trend.state];
        if (trend.state >= PressureOutlook::Falling) response["change"] = trend.delta;
        response["fahrenheit"] = app.settings().temperature_unit == UI_TEMPERATURE_FAHRENHEIT;
        auto rows = response["points"].to<JsonArray>();
        for (unsigned i = history.size(); i > 0; --i)
        {
            const auto point = history.ago(i-1);
            if (!point.valid()) { rows.add(nullptr); continue; }
            auto row = rows.add<JsonArray>();
            row.add(point.temperature);
            row.add(point.gauge);
        }
        if (response.overflowed()) return send_result(app.controlPanel(), false, "History unavailable", 503);
        send_json(app.controlPanel(), response);
    });
    module("navigation");
    module("floppy");
    app.display().registerMirror(app);
    module("jukebox");
    server.on("/api/plus/live", HTTP_GET, [this] {
        JsonDocument response;
        response["port"] = live.open(millis());
        response["path"] = "/live";
        send_json(app.controlPanel(), response);
    });
    module("theme");
    module("countdown");
    module("world");
    module("pomodoro");
    app.display().setPalette(std::max(0, paletteId(theme["mode"] | "")));
    network.begin(app, writable ? &store : nullptr);
    for (auto *command : {"start", "pause", "reset"})
    {
        const String path = String("/api/plus/pomodoro/") + command;
        server.on(path.c_str(), HTTP_POST, [this, command] {
            if (!strcmp(command, "reset")) focus.reset();
            else if (!strcmp(command, "pause")) { focus.advance(millis()); focus.running = false; }
            else focus.start(millis());
            send_result(app.controlPanel(), true, "OK");
        });
    }
    module("rotation");
}

bool Companion::save(const char *key, const JsonDocument &data)
{
    String raw;
    if (!writable || data.overflowed() || !serializeJson(data, raw)) return false;
    return store.getString(key, "") == raw || store.putString(key, raw) == raw.length();
}

bool Companion::configure(const String &key, JsonDocument &data, bool write)
{
    if (key == "navigation")
    {
        if (!write)
        {
            if (!data.set(navigation)) return false;
            auto list = data["available"].to<JsonArray>();
            for (const char *name : companion_navigation::keys)
                if (available(name)) list.add(name);
            return !data.overflowed();
        }
        data.remove("available"); // Live capabilities are never client settings.
        if (!validNavigation(data)) return false;
        if (navigation.as<JsonVariantConst>() == data.as<JsonVariantConst>()) return true;
        if (!save("navigation", data)) return false;
        navigation = std::move(data);
        redraw = true;
        return true;
    }
    if (key == "floppy")
    {
        if (!write) data.set(rules);
        else
        {
            if (!validRules(data) || !save("floppy", data)) return false;
            rules.set(data);
        }
        return true;
    }
    if (key == "rotation")
    {
        if (!write) return data.set(rotation);
        const char *mode = data["mode"] | "";
        JsonArrayConst list = data["faces"];
        if (list.isNull() || list.size() > 16 || (!list.size() && strcmp(mode, "off")) ||
            (strcmp(mode, "interval") && strcmp(mode, "weekday") && strcmp(mode, "weather") && strcmp(mode, "off")) ||
            !data["minutes"].is<uint16_t>() || data["minutes"] < 1 || data["minutes"] > 1440)
            return false;
        for (auto item : list)
        {
            const char *id = item | "";
            if (!*id || strlen(id) >= AppSettings::kCustomClockFaceNameMax ||
                safe_clockface_name(id) != id || !LittleFS.exists((String("/clockface/") + id + "/clockface.json").c_str()))
                return false;
        }
        if (!save("rotation", data)) return false;
        rotation.set(data);
        checkedFace = 0;
        return true;
    }
    if (key == "pomodoro")
    {
        if (!write)
        {
            data["focus"] = focus.focus;
            data["rest"] = focus.rest;
            data["goal"] = focus.goal;
            data["remaining"] = (focus.remaining + 999) / 1000;
            data["running"] = focus.running;
            data["completed"] = focus.completed;
            data["onBreak"] = focus.onBreak;
            return true;
        }
        JsonDocument params;
        for (auto *field : {"focus","rest","goal"})
        {
            if (!data[field].is<unsigned>() || data[field] < 1 || data[field] > 120) return false;
            params[field] = data[field];
        }
        if (!save("pomodoro", params)) return false;
        focus.focus = params["focus"];
        focus.rest = params["rest"];
        focus.goal = params["goal"];
        focus.reset();
        return true;
    }
    if (key == "world")
    {
        if (!write) return data.set(world);
        if (!validWorld(data) || !save("world", data)) return false;
        cityIndex = 0;
        redraw = true;
        return world.set(data);
    }
    if (key == "countdown")
    {
        if (!write) return data.set(countdown);
        const char *label = data["title"] | "";
        const char *target = data["target"] | "";
        const bool clear = data["target"].is<const char *>() && data["title"].is<const char *>() &&
                           !*label && !*target;
        if (!clear && (!*label || strlen(label) > 48 || !deadline(target))) return false;
        if (!save("countdown", data)) return false;
        redraw = true;
        return countdown.set(data);
    }
    if (key == "theme")
    {
        if (!write) return data.set(theme);
        if (paletteId(data["mode"] | "") < 0) return false;
        if (!save("theme", data)) return false;
        redraw = true;
        app.display().setPalette(paletteId(data["mode"] | ""));
        return theme.set(data);
    }
    if (key == "jukebox")
    {
        if (!write) return data.set(jukebox);
        if (!data["tracks"].is<JsonArray>() || data["tracks"].size() > 12 ||
            !data["volume"].is<unsigned>() || data["volume"] < 1 || data["volume"] > 100) return false;
        SoundSelector::scan();
        for (auto item : data["tracks"].as<JsonArrayConst>())
            if (!isJukeboxTrack(item)) return false;
        stopPlaylist();
        track = 0;
        if (!save("jukebox", data)) return false;
        redraw = true;
        return jukebox.set(data);
    }
    return false;
}

void Companion::action(const char *name)
{
    if (!strcmp(name, "timer") && !app.timer().active())
        app.timer().start(rules["minutes"].as<uint16_t>());
    if (!strcmp(name, "sound"))
        app.audio().play(app.localFloppyPath(), app.localFloppyVolume());
    if (!strcmp(name, "saver"))
        app.setMqttScreensaver(static_cast<uint8_t>(app.settings().screensaver_mode), true);
}

void Companion::rotate(uint32_t now)
{
    if (checkedFace && now - checkedFace < 5000) return;
    checkedFace = now;
    const char *mode = rotation["mode"] | "off";
    JsonArrayConst list = rotation["faces"];
    String next;
    if (list.size() && strcmp(mode, "off") && app.rtc().valid())
    {
        const auto date = app.rtc().now();
        uint32_t slot = date.unixtime() / 60 / std::max<unsigned>(1, rotation["minutes"] | 30U);
        if (!strcmp(mode, "weekday")) slot = (date.dayOfTheWeek() + 6) % 7;
        if (!strcmp(mode, "weather"))
        {
            const auto wx = app.wifi().snapshot();
            slot = !wx.forecast_valid || wx.weather_code <= 1 ? 0 :
                   (wx.weather_code <= 3 || wx.weather_code == 45 || wx.weather_code == 48) ? 1 : 2;
        }
        next = list[slot % list.size()] | "";
        const String path = String("/clockface/") + next + "/clockface.json";
        if (!LittleFS.exists(path.c_str()) || (next != activeFace &&
            !ProjectContract::validFile(path, false, app.settings().language))) next = "";
    }
    if (activeFace == next) return;
    activeFace = next;
    app.refreshRotatedFace();
}

uint32_t Companion::deadline(const char *text)
{
    if (!text || strlen(text) != 16) return 0;
    int y, m, d, h, min;
    if (sscanf(text, "%4d-%2d-%2dT%2d:%2d", &y, &m, &d, &h, &min) != 5 ||
        y < 2000 || y > 2099 || m < 1 || m > 12 || h < 0 || h > 23 || min < 0 || min > 59)
        return 0;
    const int days[] = {31, 28 + (y % 4 == 0), 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (d < 1 || d > days[m-1]) return 0;
    return DateTime(y, m, d, h, min, 0).unixtime();
}

void Companion::stopPlaylist()
{
    if (playing && app.audio().playbackId() == playback) app.audio().stop();
    playing = false;
}

void Companion::playTrack()
{
    const char *path = trackAt(track);
    stopPlaylist();
    app.display().takePeak();
    playing = path && LittleFS.exists(path) && app.audio().play(path, jukebox["volume"] | 40);
    playback = app.audio().playbackId();
}

void Companion::tick(uint32_t now, bool floppy, bool available)
{
    if (available && !app.screenSaverVisible() && !app.mqtt().displayActive()) rotate(now);
    if (focus.advance(now) && (available || app.plusVisible()) && !app.audio().running())
        app.audio().play("/quack.mp3", 40);
    const auto &sample = app.weather().read();
    history.sample(now, sample.valid, sample.temperature, sample.gauge_value);
    pet.update(now);
    if (playing)
    {
        if (app.audio().playbackId() != playback) playing = false;
        else if (app.audio().takeFinished())
        {
            if (++track < trackCount()) playTrack();
            else { track = 0; playing = false; }
        }
    }
    live.tick(app, now);
    app.display().expireMirror(now, app.controlPanel().running() &&
        app.controlPanel().maintenanceAllowed() && app.mirrorAllowed());
    if (sensor.changedTo(now, floppy, available))
    {
        network.enqueue(floppy, now);
        action(rules[floppy ? "insert" : "remove"] | "none");
    }
    network.tick(now, available || app.plusNetworkAvailable());
}
