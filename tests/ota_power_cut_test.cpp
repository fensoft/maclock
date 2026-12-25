// Execute the actual recovery code against a persistent volume with an
// injected reset after each durable operation. No device or disk required.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <Arduino.h>
#include "update_transaction.h"
#include "asset_policy.h"
#include <vector>
#include <cassert>
#include <map>
#include <string>
#include <iostream>

struct PowerCut {};
static unsigned operations, interrupt_at;
static void durable()
{
    if (++operations == interrupt_at) throw PowerCut{};
}

using Files = std::map<std::string, std::string>;
static Files files;
static bool directory;
static const char *running;
#define MACLOCK_VERSION running
#define MACLOCK_ASSET_SCHEMA 1
#define MACLOCK_UPDATE_TEST_DOUBLES
constexpr auto kAssetProbePath = "/base";
static const struct { const char *path; } kBundledAssets[] = {{nullptr}};
struct Log { void println(const char *) {} } logger;
#define Serial logger
struct SHA256Builder {
    void begin() {}
    void add(const uint8_t *, size_t) {}
    void calculate() {}
    String toString() { return "fixture"; }
};
struct Preferences {
    Files values;
    uint32_t bytes = 0;
    uint32_t getUInt(const char *, uint32_t) { return bytes; }
    uint8_t getUChar(const char *k, uint8_t fallback) {
        return values.count(k) ? uint8_t(values[k][0]) : fallback;
    }
    bool getBool(const char *k, bool def) { return getUChar(k, def); }
    String getString(const char *k, const char *def) { return values.count(k) ? values[k] : std::string(def); }
    size_t putUChar(const char *k, uint8_t v) { values[k] = char(v); durable(); return 1; }
    size_t putBool(const char *k, bool v) { return putUChar(k,v); }
    size_t putString(const char *k, const String &v) {
        values[k] = v.c_str(); durable(); return v.length();
    }
};
namespace fs {
struct File {
    std::string key;
    size_t offset = 0;
    explicit operator bool() const { return isDirectory() || files.count(key); }
    bool isDirectory() const { return key == "/.ota" && directory; }
    size_t size() const { return files.at(key).size(); }
    const char *path() const { return key.c_str(); }
    void close() {}
    File openNextFile() {
        for (const auto &item : files)
            if (item.first.find("/.ota/") == 0) return {item.first};
        return {};
    }
    size_t read(uint8_t *dst, size_t count) {
        size_t n = files.at(key).copy(reinterpret_cast<char *>(dst), count, offset);
        offset += n;
        return n;
    }
};
}
struct Volume {
    std::string blocked;
    bool reject(const char *path) {
        if (blocked != path) return false;
        blocked.clear();
        return true;
    }
    bool exists(const char *key) { return bool(fs::File{key}); }
    fs::File open(const char *key) { return {key}; }
    bool rename(const char *from, const char *to) {
        if (reject(from) || !files.count(from)) return false;
        files[to] = files.at(from);
        files.erase(from); durable(); return true;
    }
    bool remove(const char *key) {
        if (reject(key) || !files.erase(key)) return false;
        durable(); return true;
    }
    bool mkdir(const char *) { directory = true; durable(); return true; }
    bool rmdir(const char *path) {
        if (reject(path)) return false;
        directory = false; durable(); return true;
    }
} LittleFS;
bool valid_asset_path(const char *p) {
    return !strcmp(p,"/base") || !strcmp(p,"/added") || !strcmp(p,"/retired") ||
           !strcmp(p,"/edited") || !strncmp(p, "/clockface/", 11) || !strncmp(p, "/loading/", 9);
}
bool ensure_parent_directories(const char *) { return true; }
bool hash_file(const char *p, String &out) {
    if (!files.count(p)) return false;
    out = files.at(p); return true;
}
bool equals_digest(const String &value, const char *expected) { return value == expected; }
#include "../src/update_transaction.cpp"
using namespace update_detail;

enum class Scenario { Refresh, Corrupt, BadInventory, Rollback, Confirm, Discard };
static unsigned trial(Scenario mode, unsigned cut)
{
    running = "1";
    directory = false;
    operations = 0;
    interrupt_at = cut;
    files = {{"/base","before"}, {"/personal","untouched"}, {"/retired","stock"}, {"/edited","user"}};
    Preferences prefs;
    prefs.values["assetVer"] = "1";
    files["/.maclock-stock-v1"] = "old-inventory";
    prefs.values["stockHash"] = "old-inventory";
    const bool refresh = mode == Scenario::Refresh || mode == Scenario::Corrupt || mode == Scenario::BadInventory;
    bool candidate = false, confirmed = false;
    try {
        String error;
        assert(begin_batch(prefs, refresh, "2", "manifest", error));
        AssetRecord old = {"/base", "after", 1}, added = {"/added", "new", 0};
        files[kBatchIndex] = std::string(reinterpret_cast<char *>(&old), sizeof(old));
        AssetRecord retired = {"/retired", "stock", 2}, edited = {"/edited", "stock", 2};
        files[kBatchIndex].append(reinterpret_cast<char *>(&retired), sizeof(retired));
        files[kBatchIndex].append(reinterpret_cast<char *>(&edited), sizeof(edited));
        files[kBatchIndex].append(reinterpret_cast<char *>(&added), sizeof(added));
        durable();
        files["/.ota/owners"] = mode == Scenario::BadInventory ? "damaged" : "new-inventory"; durable();
        prefs.putString("otaOwners", "new-inventory");
        files["/.ota/n0"] = "after"; durable();
        files["/.ota/n3"] = mode == Scenario::Corrupt ? "bad" : "new"; durable();
        prefs.bytes = files[kBatchIndex].size(); durable();
        assert(set_phase(prefs, AssetPhase::Staged));
        if (mode != Scenario::Discard) {
            assert(set_phase(prefs, AssetPhase::PendingBoot));
            if (!refresh) {
                candidate = true;
                running = "2";
                assert(recover_batch(prefs, true));
                assert(files.at("/base") == "after" && files.at("/.ota/o0") == "before");
                assert(files.at("/.maclock-stock-v1") == "old-inventory");
                if (mode == Scenario::Confirm) {
                    confirmed = true;
                    durable(); // bootloader has accepted the new slot
                    assert(commit_batch(prefs));
                } else running = "1";
            }
        }
        assert(recover_batch(prefs, false));
    } catch (PowerCut &) {
        if (candidate && !confirmed) running = "1";
    }
    const unsigned exercised = operations;
    interrupt_at = 0;
    assert(recover_batch(prefs, false));
    assert(recover_batch(prefs, false));
    const bool installed = prefs.values["assetVer"] == "2";
    assert(files.at("/personal") == "untouched" && !directory);
    assert(files.at("/edited") == "user");
    assert(files.size() == 5);
    assert(files.at("/.maclock-stock-v1") == (installed ? "new-inventory" : "old-inventory"));
    assert(prefs.values["stockHash"] == files.at("/.maclock-stock-v1"));
    if (installed) assert(!files.count("/retired"));
    else assert(files.at("/retired") == "stock");
    assert(files.at("/base") == (installed ? "after" : "before"));
    if (installed) assert(files.at("/added") == "new");
    if (mode != Scenario::Refresh) assert(installed == confirmed);
    if (!cut && mode == Scenario::Refresh) assert(installed);
    assert(prefs.getUChar("otaPhase", 0) == 0);
    return exercised;
}
// This fixture represents file contents by their digest, just as hash_file
// above does. Feed policy choices into the production activation journal.
static void mixed_volume(bool refresh)
{
    const ProjectAsset stock[] = {
        {"/clockface/mac/clockface.json", "old-layout"},
        {"/clockface/mac/back.png", "old-image"},
        {"/clockface/mac2/clockface.json", "old-layout"},
        {"/clockface/mac2/obsolete.png", "obsolete"},
        {"/clockface/mac3/clockface.json", "old-layout"},
        {"/clockface/mac3/obsolete.png", "old-image"},
        {"/clockface/mac3/edited.PnG", "stock-image"},
        {"/loading/boot/loading.json", "old-layout"},
        {"/loading/boot/icon.png", "old-image"},
    };
    files = {{"/clockface/mine/clockface.json", "personal"},
             {"/loading/mine/loading.json", "custom"},
             {"/unknown", "keep"}, {"/screensaver/photo.jpg", "photo"},
             {"/downloaded/sound.mp3", "sound"}, {"/vMac.ROM", "synthetic"}};
    for (int i : {1, 6, 7, 9})
        files["/disk" + std::to_string(i) + ".dsk"] = "disk" + std::to_string(i);
    for (const auto &asset : stock) files[asset.path] = asset.digest;
    files["/clockface/mac/clockface.json"] = "local-layout";
    files["/loading/boot/icon.png"] = "local-image";
    files["/clockface/mac3/edited.PnG"] = "custom-artwork";
    Files expected = files;
    expected["/clockface/mac2/clockface.json"] = "new-layout";
    expected["/clockface/mac2/new.png"] = "added";
    if (!refresh) expected.erase("/clockface/mac2/obsolete.png");

    struct Entry { const char *path; const char *digest; AssetAction action = AssetAction::Keep; };
    std::vector<Entry> next = {
        {"/clockface/mac/back.png", "new-image"},
        {"/clockface/mac/clockface.json", "new-layout"},
        {"/clockface/mac2/clockface.json", "new-layout"},
        {"/clockface/mac2/new.png", "added"},
        {"/clockface/mac3/clockface.json", "layout-without-edited-image"},
        {"/loading/boot/icon.png", "new-image"},
        {"/loading/boot/loading.json", "new-layout"},
    };
    for (auto &entry : next) {
        const auto it = files.find(entry.path);
        entry.action = assetAction(entry.path,
            it == files.end() ? nullptr : it->second.c_str(), entry.digest, stock);
    }

    std::vector<const ProjectAsset *> obsolete;
    auto find = [&](const char *path) -> Entry * {
        for (auto &entry : next) if (!strcmp(path, entry.path)) return &entry;
        return nullptr;
    };
    auto inspect = [&](const ProjectAsset &asset) {
        const auto it = files.find(asset.path);
        if (it == files.end()) return PreviousImage::Missing;
        return it->second == asset.digest ? PreviousImage::Original : PreviousImage::Modified;
    };
    assert(planProjectChanges(next, stock, refresh, find, inspect, obsolete) == 3);
    assert(obsolete.size() == (refresh ? 0 : 1));
    Preferences prefs;
    running = "1";
    String error;
    assert(begin_batch(prefs, refresh, "2", "mixed", error));
    auto append = [&](const char *path, const char *digest, uint8_t existed) {
        AssetRecord record{};
        strcpy(record.path, path);
        strcpy(record.digest, digest);
        record.existed = existed;
        auto &index = files[kBatchIndex];
        if (existed != kRetire)
            files[batch_path(index.size() / sizeof(record)).c_str()] = digest;
        index.append(reinterpret_cast<const char *>(&record), sizeof(record));
    };
    for (const auto &entry : next)
        if (writesAsset(entry.action)) append(entry.path, entry.digest, files.count(entry.path));
    for (const auto *asset : obsolete)
        append(asset->path, asset->digest, kRetire);
    prefs.bytes = files[kBatchIndex].size();
    assert(set_phase(prefs, AssetPhase::Staged));
    assert(set_phase(prefs, AssetPhase::PendingBoot));
    if (!refresh) running = "2";
    assert(recover_batch(prefs, !refresh));
    if (!refresh) assert(commit_batch(prefs));
    assert(recover_batch(prefs, false));
    assert(files == expected);
}

// Keep one Preferences namespace and one volume across both upgrades.
// Fail a cleanup operation once, rather than resetting after a successful write.
static void upgrade_chain(bool rollback, const char *blocked)
{
    operations = interrupt_at = 0;
    directory = false;
    running = "1";
    Preferences prefs;
    prefs.values = {{"assetVer", "1"}, {"stockHash", "inventory1"}};
    files = {{"/base", "v1"}, {kStockFile, "inventory1"}, {"/personal", "keep"},
             {"/disk1.dsk", "synthetic"}, {"/edited", "custom"}};

    auto stage = [&](const char *target, const char *contents, const char *inventory) {
        String error;
        assert(begin_batch(prefs, false, target, "manifest", error));
        assert(prefs.values.at("otaSource") == running);
        AssetRecord entry = {"/base", {}, 1};
        strcpy(entry.digest, contents);
        files[kBatchIndex] = std::string(reinterpret_cast<const char *>(&entry), sizeof(entry));
        prefs.bytes = sizeof(entry);
        files["/.ota/n0"] = contents;
        files[kStagedStock] = inventory;
        prefs.putString("otaOwners", inventory);
        assert(set_phase(prefs, AssetPhase::Staged));
        assert(set_phase(prefs, AssetPhase::PendingBoot));
        running = target;
        assert(recover_batch(prefs, true));
        assert(files.at("/base") == contents);
    };
    stage("2", "v2", "inventory2");
    assert(commit_batch(prefs));
    assert(recover_batch(prefs, false));
    assert(!directory && prefs.values.at("assetVer") == "2");
    const auto previous = files;
    stage("3", "v3", "inventory3");
    assert(files.at("/.ota/o0") == "v2");
    assert(files.at(kStockFile) == "inventory2");
    LittleFS.blocked = blocked;
    if (rollback)
    {
        running = "2";
        assert(!recover_batch(prefs, false));
    }
    else assert(!commit_batch(prefs));
    assert(LittleFS.blocked.empty());
    assert(prefs.getUChar("otaPhase", 0) != 0);
    String error;
    assert(!begin_batch(prefs, false, "4", "manifest", error));
    assert(recover_batch(prefs, false));
    assert(recover_batch(prefs, false));
    auto expected = previous;
    if (!rollback)
    {
        expected["/base"] = "v3";
        expected[kStockFile] = "inventory3";
    }
    assert(!directory && files == expected);
    assert(prefs.values.at("assetVer") == running);
    assert(prefs.values.at("stockHash") == files.at(kStockFile));
    assert(prefs.getUChar("otaPhase", 1) == 0);
}

int main()
{
    for (auto path : {kBatchIndex, "/.ota", "/.ota/o0", kStagedStock})
    {
        upgrade_chain(false, path);
        upgrade_chain(true, path);
    }
    std::cout << "8 chained upgrade failure and retry cases passed\n";
    mixed_volume(false);
    mixed_volume(true);
    unsigned total = 0;
    for (auto scenario : {Scenario::Refresh, Scenario::Corrupt, Scenario::BadInventory, Scenario::Rollback,
                          Scenario::Confirm, Scenario::Discard}) {
        const auto count = trial(scenario,0);
        for (unsigned i = 1; i <= count; ++i) {
            assert(trial(scenario, i) == i);
            ++total;
        }
    }
    std::cout << total << " simulated power cuts passed\n";
}
