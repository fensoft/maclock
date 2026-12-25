#ifdef MACLOCK_LOCAL
#include "host_compat.h"
#endif

#ifdef MACLOCK_CONFIGURATION_ARCHIVE_COMBINED_SOURCE
struct ConfigurationArchive::State
{
    ControlPanelEventSink *events = nullptr;
    ArchiveUpload<ControlPanelEventSink, RestoreParser> upload;
    bool blocked_by_update = false;
};

void ConfigurationArchive::begin(
    ControlPanelEventSink &events)
{
    if (!state_)
        state_ = new State();
    cancelUpload();
    state_->events = &events;
}

void ConfigurationArchive::sendExport(WebServer &server)
{
    if (!state_ || !state_->events)
    {
        std::vector<String> warnings;
        send_result(
            server, false,
            "Control service is unavailable",
            warnings, false, 503);
        return;
    }

    if (!state_->events->beginControlPanelNetworkTransfer())
    {
        std::vector<String> warnings;
        send_result(server, false, "Transfer busy - try again", warnings, false, 503);
        return;
    }
    TransferSlices slices(server, *state_->events);
    std::vector<ExportEntry> entries;
    String error;
    if (!build_export_entries(
            *state_->events, slices, entries, error))
    {
        state_->events->endControlPanelNetworkTransfer();
        std::vector<String> warnings;
        send_result(
            server, false, error.c_str(),
            warnings, false, 500);
        return;
    }

    char timestamp[24] = {};
    const time_t now = time(nullptr);
    struct tm local_time = {};
#ifdef MACLOCK_LOCAL
    if (maclock_localtime(now, local_time))
#else
    if (localtime_r(&now, &local_time))
#endif
    {
        strftime(
            timestamp, sizeof(timestamp),
            "%Y-%m-%d_%H-%M-%S", &local_time);
    }
    const String filename =
        String("attachment; filename=\"maclock-backup-") +
        (timestamp[0] ? timestamp : "unknown-time") +
        ".zip\"";

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "Content-Disposition", filename);
    // Stored ZIP32: one local header, central header and two names per file.
    uint64_t length = 22;
    for (const auto &entry : entries)
        length += 76ULL + 2 * entry.archive_name.length() + entry.size;
    if (length >= UINT32_MAX)
    {
        state_->events->endControlPanelNetworkTransfer();
        server.send(500, "text/plain", "Backup exceeds ZIP32 limit");
        return;
    }
    server.setContentLength(static_cast<size_t>(length));
    server.send(200, "application/zip", "");
    if (!stream_zip(slices, entries))
    {
#ifndef MACLOCK_LOCAL
        server.client().stop(); // never mark a truncated ZIP complete
#endif
    }
    state_->events->endControlPanelNetworkTransfer();
}

bool ConfigurationArchive::recoveryPending()
{
    return LittleFS.exists(kRestoreJournal);
}

bool ConfigurationArchive::recover(ControlPanelEventSink &events)
{
    if (recoveryPending() && !rollback_restore(events, true))
        return false;
    remove_tree(kRestoreRoot);
    return true;
}

void ConfigurationArchive::cancelUpload()
{
    if (!state_) return;
    state_->blocked_by_update = false;
    state_->upload.cancel();
}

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
    ControlPanelConfiguration configuration;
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
    const auto previous = events.controlPanelConfiguration();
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
#endif
