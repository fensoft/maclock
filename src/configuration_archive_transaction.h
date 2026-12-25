// Included in the archive's private namespace after the settings codec.
// The pending journal is published before any live rename. Removing it is
// the commit point; while it exists the staging tree must never be purged.
static bool prepare_restore(const std::vector<String> &media,
                            const ControlPanelConfiguration &previous, bool settings)
{
    String snapshot;
    serialize_configuration(previous, snapshot);
    ControlPanelConfiguration check;
    String error;
    if (!deserialize_configuration(snapshot, check, error))
        return false;

    JsonDocument journal;
    journal["previous"] = snapshot;
    journal["settings"] = settings;
    JsonArray files = journal["files"].to<JsonArray>();
    for (const String &name : media)
    {
        const String path = restore_destination(name);
        if (!path.length())
            return false;
        const bool existed = LittleFS.exists(path.c_str());
        if (existed)
        {
            File file = LittleFS.open(path.c_str(), "r");
            if (!file || file.isDirectory())
                return false;
        }
        JsonObject item = files.add<JsonObject>();
        item["name"] = name;
        item["existed"] = existed;
    }
    String json;
    if (journal.overflowed() || serializeJson(journal, json) != measureJson(journal))
        return false;
    File draft = LittleFS.open(kRestoreDraft, "w");
    if (!draft)
        return false;
    const bool complete = draft.write(
        reinterpret_cast<const uint8_t *>(json.c_str()), json.length()) == json.length();
    draft.close();
    if (!complete)
        return false;
    File saved = LittleFS.open(kRestoreDraft, "r");
    if (!saved || saved.size() != json.length())
        return false;
    uint8_t bytes[256];
    for (size_t offset = 0; offset < json.length(); offset += sizeof(bytes))
    {
        const size_t count = std::min<size_t>(sizeof(bytes), json.length() - offset);
        if (saved.read(bytes, count) != count ||
            memcmp(bytes, json.c_str() + offset, count) != 0)
            return false;
    }
    saved.close();
    return LittleFS.rename(kRestoreDraft, kRestoreJournal);
}

static bool install_media(const std::vector<String> &media)
{
    for (size_t i = 0; i < media.size(); ++i)
    {
        const String path = restore_destination(media[i]);
        if (!ensure_parent_directories(path.c_str()))
            return false;
        if (LittleFS.exists(path.c_str()))
        {
#ifdef MACLOCK_LOCAL
            // The desktop filesystem can rename only overlay files.
            File writable = LittleFS.open(path.c_str(), "r+");
            if (!writable)
                return false;
            writable.close();
#endif
            const String old = transaction_file("old", i);
            if (!LittleFS.rename(path.c_str(), old.c_str()))
                return false;
        }
        const String staged = transaction_file("new", i);
        if (!LittleFS.rename(staged.c_str(), path.c_str()))
            return false;
    }
    return true;
}

static bool rollback_restore(ControlPanelEventSink &events, bool restore_settings)
{
    File file = LittleFS.open(kRestoreJournal, "r");
    JsonDocument journal;
    if (!file || deserializeJson(journal, file))
        return false;
    file.close();
    JsonArrayConst files = journal["files"];
    if (files.isNull() || files.size() > kMaxArchiveEntries ||
        !journal["previous"].is<const char *>())
        return false;

    // Repeatable after a reset during rollback: a consumed old file means
    // that original was never moved, or has already been put back.
    for (size_t n = files.size(); n > 0; --n)
    {
        const size_t i = n - 1;
        const String path = restore_destination(files[i]["name"] | "");
        if (!path.length() || !files[i]["existed"].is<bool>())
            return false;
        const String old = transaction_file("old", i);
        if (files[i]["existed"].as<bool>())
        {
            if (LittleFS.exists(old.c_str()) &&
                !LittleFS.rename(old.c_str(), path.c_str()))
                return false;
        }
        else if (!LittleFS.exists(transaction_file("new", i).c_str()) &&
                 LittleFS.exists(path.c_str()) && !LittleFS.remove(path.c_str()))
            return false;
    }
    SoundSelector::scan();
    if (restore_settings && (journal["settings"] | true))
    {
        ControlPanelConfiguration previous;
        bool network_changed = false;
        String error;
        if (!deserialize_configuration(journal["previous"].as<const char *>(), previous, error) ||
            !events.applyControlConfiguration(previous, network_changed))
            return false;
    }
    return LittleFS.remove(kRestoreJournal);
}
