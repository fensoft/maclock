#if !defined(MACLOCK_LOCAL) || defined(MACLOCK_UPDATE_TEST_DOUBLES)
#include "update_journal.h"
#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include "update_operations.h"
#include "project_assets.h"
#include "maclock_version.h"
#include <LittleFS.h>
#include <SHA2Builder.h>
#endif

namespace update_detail
{
#ifndef MACLOCK_UPDATE_TEST_DOUBLES
static constexpr char kAssetProbePath[] =
    "/clockface/macintosh/clockface.json";
static bool ensure_parent_directories(const char *path)
{
    if (!valid_asset_path(path))
        return false;
    char directory[192] = {};
    strlcpy(directory, path, sizeof(directory));
    for (char *cursor = directory + 1; *cursor; ++cursor)
    {
        if (*cursor != '/')
            continue;
        *cursor = '\0';
        if (!LittleFS.exists(directory) &&
            !LittleFS.mkdir(directory))
        {
            return false;
        }
        *cursor = '/';
    }
    return true;
}

#endif
// Nothing in the live tree changes until the matching image actually boots.
// Each old file is moved, not copied. The index is durable before PendingBoot.
constexpr char kBatchDir[] = "/.ota";
// Do not infer ownership of a hidden file from its name alone.
bool matches_stock(const char *path, const String &expected)
{
    String actual;
    return expected.length() && hash_file(path, actual) && actual == expected;
}

static bool publish_stock(Preferences &prefs)
{
    const String expected = prefs.getString("otaOwners", "-");
    if (expected == "-") return true; // journals created by the bridge
    if (LittleFS.exists(kStagedStock))
    {
        if (!matches_stock(kStagedStock, expected) ||
            (LittleFS.exists(kStockFile) &&
             !matches_stock(kStockFile, prefs.getString("stockHash", ""))) ||
            !LittleFS.rename(kStagedStock, kStockFile))
            return false;
    }
    // A reset may have completed the rename but not the NVS write.
    return matches_stock(kStockFile, expected) &&
           prefs.putString("stockHash", expected) == expected.length();
}
String batch_path(size_t index, bool old)
{
    return String(old ? "/.ota/o" : "/.ota/n") + String(index);
}

bool set_phase(Preferences &prefs, AssetPhase phase)
{
    return prefs.putUChar("otaPhase", static_cast<uint8_t>(phase)) == 1;
}

bool clear_batch(Preferences &prefs)
{
    if (LittleFS.exists(kBatchDir))
    {
        fs::File dir = LittleFS.open(kBatchDir);
        if (!dir || !dir.isDirectory()) return false;
        while (fs::File entry = dir.openNextFile())
        {
            const String path = entry.path();
            entry.close();
            if (!LittleFS.remove(path.c_str())) return false;
        }
        dir.close();
        if (!LittleFS.rmdir(kBatchDir)) return false;
    }
    return prefs.putString("otaOwners", "-") == 1 && set_phase(prefs, AssetPhase::Idle);
}

bool begin_batch(Preferences &prefs, bool refresh, const char *target,
                 const String &payload, String &error)
{
    SHA256Builder hash;
    hash.begin();
    hash.add(reinterpret_cast<const uint8_t *>(payload.c_str()), payload.length());
    hash.calculate();
    if (prefs.getUChar("otaPhase", 0) || LittleFS.exists(kBatchDir) ||
        !prefs.putString("otaOwners", "-") ||
        !prefs.putString("otaSource", MACLOCK_VERSION) ||
        !prefs.putString("assetTarget", target) ||
        !prefs.putString("otaManifest", hash.toString()) ||
        !prefs.putBool("otaRefresh", refresh) ||
        !set_phase(prefs, AssetPhase::Preparing) ||
        !LittleFS.mkdir(kBatchDir))
    {
        error = "Cannot start asset journal; restart to recover";
        return false;
    }
    return true;
}

bool replay_batch(Preferences &prefs, bool undo)
{
    if (!undo)
    {
        const String expected = prefs.getString("otaOwners", "-");
        if (!(expected == "-") && !matches_stock(kStagedStock, expected))
            return false;
    }
    fs::File index = LittleFS.open(kBatchIndex);
    if (!index || index.size() != prefs.getUInt("otaBytes", UINT32_MAX) ||
        index.size() % sizeof(AssetRecord)) return false;
    const size_t count = index.size() / sizeof(AssetRecord);
    for (size_t i = 0; i < count; ++i)
    {
        AssetRecord record = {};
        if (index.read(reinterpret_cast<uint8_t *>(&record), sizeof(record)) != sizeof(record) ||
            record.path[191] || record.digest[64] || !valid_asset_path(record.path))
            return false;
        const String staged = batch_path(i), backup = batch_path(i, true);
        const char *path = record.path;
        if (undo)
        {
            if (LittleFS.exists(backup.c_str()))
            {
                if (!LittleFS.rename(backup.c_str(), path)) return false;
            }
            else if (!record.existed && !LittleFS.exists(staged.c_str()) &&
                     LittleFS.exists(path) && !LittleFS.remove(path)) return false;
            continue;
        }
        if (record.existed == kRetire)
        {
            // Recheck the baseline at activation. A user edit made after
            // staging wins. Keep the old image until firmware confirmation.
            if (LittleFS.exists(backup.c_str()) || !LittleFS.exists(path))
                continue;
            String installed;
            if (hash_file(path, installed) && equals_digest(installed, record.digest) &&
                !LittleFS.rename(path, backup.c_str()))
                return false;
            continue;
        }
        if (record.existed > 1) return false;
        if (LittleFS.exists(staged.c_str()))
        {
            if (!ensure_parent_directories(path)) return false;
            if (record.existed && !LittleFS.exists(backup.c_str()) &&
                !LittleFS.rename(path, backup.c_str())) return false;
            if (LittleFS.exists(path) || !LittleFS.rename(staged.c_str(), path))
                return false;
        }
        String digest;
        if (!hash_file(path, digest) || !equals_digest(digest, record.digest)) return false;
    }
    return true;
}

bool commit_batch(Preferences &prefs)
{
    if (!set_phase(prefs, AssetPhase::Committed)) return false;
    return publish_stock(prefs) &&
           prefs.putString("assetVer", prefs.getString("assetTarget", "")) &&
           prefs.putUChar("assetSchema", MACLOCK_ASSET_SCHEMA) && clear_batch(prefs);
}

bool required_assets_present(Preferences &prefs)
{
    if (!LittleFS.exists(kAssetProbePath)) return false;
    const String face = String("/clockface/") + prefs.getString("custom_face", "macintosh") + "/";
    const String loading = String("/loading/") + prefs.getString("loading_screen", "") + "/";
    for (const auto &asset : kBundledAssets)
    {
        if (!asset.path) continue;
        if ((!strncmp(asset.path, face.c_str(), face.length()) ||
             !strncmp(asset.path, loading.c_str(), loading.length()) ||
             !strncmp(asset.path, "/clockface/macintosh/", 21)) &&
            !LittleFS.exists(asset.path))
            return false;
    }
    return true;
}

bool recover_batch(Preferences &prefs, bool pending)
{
    const auto phase = static_cast<AssetPhase>(prefs.getUChar("otaPhase", 0));
    const bool refresh = prefs.getBool("otaRefresh", false);
    const auto action = assetBootAction(phase, refresh,
        prefs.getString("assetTarget", "") == MACLOCK_VERSION);
    switch (action)
    {
    case BootAction::None: return phase == AssetPhase::Idle;
    case BootAction::Discard: return clear_batch(prefs);
    case BootAction::Activate:
        if (replay_batch(prefs, false))
            return pending || commit_batch(prefs);
        // A paired install rolls back through the bootloader. A refresh
        // keeps the same image, so persist the direction before restoring
        // any file. A second power cut must never resume forward replay.
        if (!refresh || !set_phase(prefs, AssetPhase::RollingBack))
            return false;
        Serial.println("Asset refresh failed verification; restoring previous files");
        [[fallthrough]];
    case BootAction::Restore:
        return replay_batch(prefs, true) && set_phase(prefs, AssetPhase::RolledBack) &&
               clear_batch(prefs);
    case BootAction::Finalize: return commit_batch(prefs);
    }
    return false;
}

} // namespace update_detail
#endif
