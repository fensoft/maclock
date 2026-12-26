#include "configuration_archive_internal.h"
#include "sound_selector.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

namespace archive_detail
{
static void append_sound_warning(
    char *path, size_t path_size,
    const char *fallback, const char *field,
    std::vector<String> &warnings)
{
    // Keep an explicit built-in preference when the stock assets are
    // temporarily unavailable. A later asset refresh can restore that file.
    if (SoundSelector::isStockPath(path) && !LittleFS.exists(path))
    {
        warnings.push_back(String(field) + " is unavailable; kept " + path);
        return;
    }
    const char *resolved =
        SoundSelector::resolvePath(path, fallback);
    if (strcasecmp(resolved, path) == 0)
        return;
    warnings.push_back(
        String(field) + " was missing; " +
        resolved + " was selected");
    strlcpy(path, resolved, path_size);
}

void resolve_restored_sounds(
    ControlPanelConfiguration &configuration,
    std::vector<String> &warnings)
{
    SoundSelector::scan();
    if (configuration.mqtt.present)
        append_sound_warning(configuration.mqtt.sound, sizeof(configuration.mqtt.sound),
                             "/quack.mp3", "MQTT sound", warnings);
    append_sound_warning(
        configuration.startup_sound,
        sizeof(configuration.startup_sound),
        "/startup.mp3", "Startup sound", warnings);
    append_sound_warning(
        configuration.floppy_sound,
        sizeof(configuration.floppy_sound),
        "/floppy.mp3", "Floppy sound", warnings);
    append_sound_warning(
        configuration.chime_sound,
        sizeof(configuration.chime_sound),
        "/quack.mp3", "Chime sound", warnings);
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        char field[24];
        snprintf(field, sizeof(field), "Timer %u sound", unsigned(i + 1));
        auto &timer = configuration.timers[i];
        append_sound_warning(timer.sound, sizeof(timer.sound), "/quack.mp3", field, warnings);
    }
    for (size_t index = 0;
         index < kControlPanelAlarmCount; ++index)
    {
        char field[24];
        snprintf(
            field, sizeof(field), "Alarm %u sound",
            static_cast<unsigned>(index + 1));
        append_sound_warning(
            configuration.alarms[index].sound,
            sizeof(configuration.alarms[index].sound),
            "/quack.mp3", field, warnings);
    }
}

void send_result(
    WebServer &server, bool ok, const char *message,
    const std::vector<String> &warnings,
    bool network_changed, int status)
{
    JsonDocument document;
    document["ok"] = ok;
    document["message"] = message;
    document["networkChanged"] = network_changed;
    JsonArray warning_array =
        document["warnings"].to<JsonArray>();
    for (const String &warning : warnings)
        warning_array.add(warning);
    String response;
    serializeJson(document, response);
    server.sendHeader("Cache-Control", "no-store");
    server.send(status, "application/json", response);
}

} // namespace archive_detail
