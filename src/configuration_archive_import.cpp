#ifdef MACLOCK_LOCAL
#include "host_compat.h"
#endif

#ifdef MACLOCK_CONFIGURATION_ARCHIVE_COMBINED_SOURCE
struct ConfigurationArchive::State
{
    ControlPanelEventSink *events = nullptr;
    RestoreParser restore;
    bool upload_started = false;
    bool upload_finished = false;
    bool transfer_active = false;
    String upload_error;
};

void ConfigurationArchive::begin(
    ControlPanelEventSink &events)
{
    if (!state_)
        state_ = new State();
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
    if (!state_ || !state_->transfer_active)
        return;
    state_->transfer_active = false;
    state_->upload_started = false;
    state_->upload_finished = false;
    state_->restore.abort();
    state_->events->endControlPanelNetworkTransfer();
}

void ConfigurationArchive::receiveUpload(WebServer &server, bool preview)
{
    if (!state_ || !state_->events)
        return;
    HTTPUpload &upload = server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        cancelUpload();
        state_->upload_error.clear();
        if (!state_->events->beginControlPanelNetworkTransfer())
        {
            state_->upload_error = "Transfer busy - try again";
            return;
        }
        state_->transfer_active = true;
        state_->upload_started = state_->restore.begin(restore_parts(server), preview);
        if (state_->upload_started)
            return;
    }
    else if (!state_->upload_started)
        return;
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (state_->restore.feed(upload.buf, upload.currentSize))
            return;
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        state_->upload_error = "Backup upload was cancelled";
        cancelUpload();
        return;
    }
    else if (upload.status == UPLOAD_FILE_END && state_->restore.finish())
    {
        state_->upload_started = false;
        state_->upload_finished = true;
        return;
    }
    state_->upload_error = state_->restore.error();
    cancelUpload();
}

void ConfigurationArchive::finishUpload(WebServer &server)
{
    std::vector<String> warnings;
    if (!state_ || !state_->events)
    {
        send_result(server, false, "Control service is unavailable", warnings, false, 503);
        return;
    }

    ControlPanelConfiguration configuration;
    String error = state_->upload_error;
    state_->upload_error.clear();
    if (!state_->upload_finished ||
        !deserialize_configuration(state_->restore.configuration(), configuration, error))
    {
        cancelUpload();
        send_result(server, false, error.length() ? error.c_str() : "No backup was uploaded",
                    warnings, false, 400);
        return;
    }

    ControlPanelEventSink &events = *state_->events;
    const auto &media = state_->restore.media();
    const auto previous = events.controlPanelConfiguration();
    const bool settings = state_->restore.settingsSelected();
    const bool conflict = settings && configuration.mqtt.conflictsWith(previous.mqtt);
    if (state_->restore.preview())
    {
        JsonDocument result;
        result["settings"] = settings;
        result["mqttConflict"] = conflict;
        auto replace = result["replace"].to<JsonArray>();
        auto add = result["add"].to<JsonArray>();
        AssetBudget budget;
        budget.directory();
        budget.journal = 8192; // settings snapshot and JSON framing
        std::vector<String> directories;
        for (size_t i = 0; i < media.size(); ++i)
        {
            const String path = restore_destination(media[i]);
            const bool exists = LittleFS.exists(path.c_str());
            if (exists) replace.add(path);
            else add.add(path);
            budget.add(state_->restore.sizes()[i], 64 + 2 * path.length());
            if (exists) continue;
            for (const char *slash = strchr(path.c_str() + 1, '/'); slash; slash = strchr(slash + 1, '/'))
            {
                const String parent = path.substring(0, slash - path.c_str());
                if (std::find(directories.begin(), directories.end(), parent) != directories.end())
                    continue;
                directories.push_back(parent);
                if (!LittleFS.exists(parent.c_str())) budget.directory();
            }
        }
        const size_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
        const size_t available = total > used ? total - used : 0;
        result["available"] = available;
        result["required"] = budget.peak();
        result["fits"] = budget.peak() <= available;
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
    for (size_t i = 0; i < media.size(); ++i)
    {
        const auto &name = media[i];
        const bool loading = name.startsWith("loading/");
        if (!loading && !name.startsWith("clockface/")) continue;
        const char *leaf = strrchr(name.c_str(), '/');
        if (!leaf || strcmp(leaf, loading ? "/loading.json" : "/clockface.json")) continue;
        const String prefix = name.substring(0, leaf - name.c_str() + 1);
        auto file = LittleFS.open(transaction_file("new", i).c_str(), "r");
        const auto available = [&](const char *asset) {
            const String path = prefix + asset;
            for (const auto &entry : media)
                if (entry == path) return true;
            return LittleFS.exists((String("/") + path).c_str());
        };
        const size_t bytes = file ? file.size() : 0;
        JsonDocument project;
        const bool valid = bytes && bytes <= ProjectContract::MaxBytes &&
            !deserializeJson(project, file) && ProjectContract::valid(project, loading, bytes) &&
            ProjectContract::hasAssets(project, available);
        file.close();
        if (!valid)
        {
            cancelUpload();
            send_result(server, false, "Invalid project in backup", warnings, false, 400);
            return;
        }
    }
    bool network_changed = false;
    bool settings_started = false;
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
