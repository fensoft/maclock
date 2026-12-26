#include "configuration_archive_state.h"
#include "project_file.h"
#include "update_transaction.h"
#include "sound_selector.h"
#include <algorithm>
#include <memory>
#include <new>

using namespace archive_detail;

void ConfigurationArchive::receiveUpload(WebServer &server, bool preview)
{
    if (!state_ || !state_->events) return;
    const HTTPUpload &part = server.upload();
    if (part.status == UPLOAD_FILE_START)
    {
        const uint8_t parts = restore_parts(server);
        state_->blocked_by_update = !preview && (parts & (Faces | Loading)) && LittleFS.exists(kBatchIndex);
        if (state_->blocked_by_update)
            state_->upload.cancel();
        else
            state_->upload.start(*state_->events, parts, preview);
    }
    else
        state_->upload.receive(part);
}

// Settings can be restored before media. Report unresolved selections
// without dropping their IDs or blocking a later media-only import.
static bool selected_project_ready(const String &directory, bool loading, UiLanguage language,
                                   const std::vector<String> &media)
{
    const auto incoming = [&](const String &path) {
        return std::find(media.begin(), media.end(), path) != media.end();
    };
    const String manifest = directory + (loading ? "/loading.json" : "/clockface.json");
    if (incoming(manifest))
        return true; // Already validated by RestoreParser.
    auto file = LittleFS.open((String("/") + manifest).c_str(), "r");
    if (!file || file.isDirectory() || file.size() > ProjectContract::MaxBytes)
        return false;
    const size_t bytes = file.size();
    JsonDocument project;
    if (deserializeJson(project, file) || !ProjectContract::valid(project, loading, bytes, language))
        return false;
    file.close();
    return ProjectContract::hasAssets(project, [&](const char *name) {
        const String path = directory + "/" + name;
        if (incoming(path)) return true;
        auto asset = LittleFS.open((String("/") + path).c_str(), "r");
        return asset && !asset.isDirectory() && asset.size();
    });
}

void ConfigurationArchive::finishUpload(WebServer &server)
{
    std::vector<String> warnings;
    if (!state_ || !state_->events)
    {
        send_result(server, false, "Control service is unavailable", warnings, false, 503);
        return;
    }

    if (state_->blocked_by_update)
    {
        state_->blocked_by_update = false;
        send_result(server, false, kProjectUpdatePending, warnings, false, 409);
        return;
    }
    // Both schedules remain live while preparing the rollback journal.
    // Keep these larger snapshots off the Arduino loop's stack.
    std::unique_ptr<ControlPanelConfiguration> incoming(new (std::nothrow) ControlPanelConfiguration);
    if (!incoming)
    {
        cancelUpload();
        send_result(server, false, "Cannot allocate restore settings", warnings, false, 503);
        return;
    }
    auto &configuration = *incoming;
    auto &upload = state_->upload;
    auto &restore = upload.restore;
    String error = upload.error;
    upload.error.clear();
    if (!upload.ready() ||
        !deserialize_configuration(restore.configuration(), configuration, error))
    {
        cancelUpload();
        send_result(server, false, error.length() ? error.c_str() : "No backup was uploaded",
                    warnings, false, 400);
        return;
    }

    ControlPanelEventSink &events = *state_->events;
    const auto &media = restore.media();
    std::unique_ptr<ControlPanelConfiguration> saved(
        new (std::nothrow) ControlPanelConfiguration(events.controlPanelConfiguration()));
    if (!saved)
    {
        cancelUpload();
        send_result(server, false, "Cannot allocate rollback settings", warnings, false, 503);
        return;
    }
    const auto &previous = *saved;
    const bool settings = restore.settingsSelected();
    const bool conflict = settings && configuration.mqtt.conflictsWith(previous.mqtt);
    std::vector<String> missing_projects;
    if (settings)
    {
        for (bool loading : {false, true})
        {
            const char *id = loading ? configuration.settings.loading_screen
                                     : configuration.settings.custom_clock_face;
            if (!*id) continue;
            const String directory = String(loading ? "loading/" : "clockface/") + id;
            if (strpbrk(id, "/\\") || !valid_relative_path(id) ||
                !selected_project_ready(directory, loading, configuration.settings.language, media))
                missing_projects.push_back(directory);
        }
    }
    if (restore.preview())
    {
        JsonDocument result;
        auto missing = result["missingProjects"].to<JsonArray>();
        for (const auto &directory : missing_projects) missing.add(directory);
        result["settings"] = settings;
        result["mqttConflict"] = conflict;
        // Bit order matches the selector. Null means excluded, zero means
        // selected but empty. Neither removes files from the device.
        auto counts = result["counts"].to<JsonArray>();
        for (unsigned bit = Settings; bit <= Rom; bit <<= 1)
        {
            if (!restore.selected(bit)) counts.add(nullptr);
            else if (bit == Settings) counts.add(1);
            else counts.add(std::count_if(media.begin(), media.end(),
                [bit](const String &name) { return media_part(name) == bit; }));
        }
        auto replace = result["replace"].to<JsonArray>();
        auto add = result["add"].to<JsonArray>();
        for (const auto &name : media)
        {
            const String path = restore_destination(name);
            if (LittleFS.exists(path.c_str())) replace.add(path);
            else add.add(path);
        }
        result["available"] = restore.available();
        result["required"] = restore.required();
        result["fits"] = restore.required() <= restore.available();
        result["ok"] = true;
        cancelUpload();
        if (result.overflowed())
        {
            send_result(server, false, "Cannot build preview", warnings, false, 503);
            return;
        }
        String json;
        serializeJson(result, json);
        server.sendHeader("Cache-Control", "no-store");
        server.send(200, "application/json", json);
        return;
    }
    if (conflict)
    {
        cancelUpload();
        send_result(server, false, "Cannot reuse a saved password for another MQTT broker",
                    warnings, false, 409);
        return;
    }
    bool network_changed = false;
    bool settings_started = false;
    for (const auto &directory : missing_projects)
        warnings.push_back(String("Selected project unavailable: ") + directory);
    if (!prepare_restore(media, previous, settings))
        error = "Could not prepare restore; check storage space";
    else if (!install_media(media))
        error = "Could not install restored files";
    else
    {
        if (settings)
        {
            resolve_restored_sounds(configuration, warnings);
            settings_started = true;
        }
        if ((settings && !events.applyControlConfiguration(configuration, network_changed)) ||
            !LittleFS.remove(kRestoreJournal))
            error = "Configuration could not be committed";
    }

    if (error.length())
    {
        if (recoveryPending() && !rollback_restore(events, settings_started))
            error = "Restore interrupted; restart Maclock to retry recovery";
        cancelUpload();
        send_result(server, false, error.c_str(), warnings, false, 500);
        return;
    }

    if (!settings)
    {
        SoundSelector::scan();
        events.clockProjectCommitted(previous.settings.custom_clock_face);
    }
    if (settings && strcmp(previous.wifi.ssid, configuration.wifi.ssid) != 0)
        warnings.push_back("The Wi-Fi password was not restored; Maclock kept its current password");
    cancelUpload();
    send_result(server, true, network_changed ? "Backup restored; reconnecting to Wi-Fi"
                                              : "Backup restored",
                warnings, network_changed, 200);
}
