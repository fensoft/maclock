// Execute the actual recovery code against a persistent volume with an
// injected reset after each durable operation. No device or disk required.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <Arduino.h>
#include "update_transaction.h"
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
#define MACLOCK_UPDATE_INSTALL_FRAGMENT
constexpr auto kAssetProbePath = "/base";
static const struct { const char *path; } kBundledProjects[] = {{nullptr}};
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
    bool exists(const char *key) { return bool(fs::File{key}); }
    fs::File open(const char *key) { return {key}; }
    bool rename(const char *from, const char *to) {
        if (!files.count(from)) return false;
        files[to] = files.at(from);
        files.erase(from); durable(); return true;
    }
    bool remove(const char *key) {
        if (!files.erase(key)) return false;
        durable(); return true;
    }
    bool mkdir(const char *) { directory = true; durable(); return true; }
    bool rmdir(const char *) { directory = false; durable(); return true; }
} LittleFS;
bool valid_asset_path(const char *p) { return !strcmp(p,"/base") || !strcmp(p,"/added") || !strcmp(p,"/retired") || !strcmp(p,"/edited"); }
bool ensure_parent_directories(const char *) { return true; }
bool hash_file(const char *p, String &out) {
    if (!files.count(p)) return false;
    out = files.at(p); return true;
}
bool equals_digest(const String &value, const char *expected) { return value == expected; }
#include "../src/update_transaction.cpp"

enum class Scenario { Refresh, Corrupt, Rollback, Confirm, Discard };
static unsigned trial(Scenario mode, unsigned cut)
{
    running = "1";
    directory = false;
    operations = 0;
    interrupt_at = cut;
    files = {{"/base","before"}, {"/personal","untouched"}, {"/retired","stock"}, {"/edited","user"}};
    Preferences prefs;
    prefs.values["assetVer"] = "1";
    const bool refresh = mode == Scenario::Refresh || mode == Scenario::Corrupt;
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
    assert(files.size() == 4);
    if (installed) assert(!files.count("/retired"));
    else assert(files.at("/retired") == "stock");
    assert(files.at("/base") == (installed ? "after" : "before"));
    if (installed) assert(files.at("/added") == "new");
    if (mode != Scenario::Refresh) assert(installed == confirmed);
    if (!cut && mode == Scenario::Refresh) assert(installed);
    assert(prefs.getUChar("otaPhase", 0) == 0);
    return exercised;
}
int main()
{
    unsigned total = 0;
    for (auto scenario : {Scenario::Refresh, Scenario::Corrupt, Scenario::Rollback,
                          Scenario::Confirm, Scenario::Discard}) {
        const auto count = trial(scenario,0);
        for (unsigned i = 1; i <= count; ++i) {
            assert(trial(scenario, i) == i);
            ++total;
        }
    }
    std::cout << total << " simulated power cuts passed\n";
}
