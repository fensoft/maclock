#include "media_provision.h"
#include <cassert>
#include <map>
#include <string>

struct Volume {
    std::map<std::string, size_t> files;
    struct File {
        size_t length;
        explicit operator bool() const { return length != 0; }
        size_t size() const { return length; }
        void close() {}
    };
    bool exists(const char *path) { return files.count(path); }
    File open(const char *path, const char *) { return {exists(path) ? files.at(path) : 0}; }
    void remove(const char *path) { files.erase(path); }
    bool rename(const char *from, const char *to) {
        assert(!exists(to));
        files[to] = files.at(from);
        remove(from);
        return true;
    }
};

enum class Fault { None, Offline, Interrupted, BadPin, BadSize, Extract, Competing };

static void check(Fault fault)
{
    Volume fs;
    media_provision::Session session;
    assert(!session.cancel() && session.start() && !session.start());
    fs.files = {{"/.maclock-media-0.tmp", 11}, {"/System7.zip.download", 12},
                {"/disk1.dsk.download", 13}, {"/vMac.ROM.download", 14}};
    auto expected = fs.files;
    unsigned downloads = 0, verifications = 0, extractions = 0;
    auto download = [&](const char *path, bool rom) {
        ++downloads;
        assert(!fs.exists(path));
        if (fault == Fault::Offline) return false;
        fs.files[path] = rom ? (fault == Fault::BadSize ? 131073 : 131072) : 100;
        return fault != Fault::Interrupted;
    };
    auto verify = [&](const char *path, bool rom) {
        ++verifications;
        assert(fs.exists(path));
        if (fault == Fault::Competing && rom) fs.files["/vMac.ROM"] = 17;
        return fault != Fault::BadPin;
    };
    auto extract = [&](const char *archive, const char *disk) {
        ++extractions;
        assert(fs.files.at(archive) == 100 && !fs.exists(disk));
        fs.files[disk] = fault == Fault::BadSize ? 513 : 512;
        if (fault == Fault::Competing) fs.files["/disk1.dsk"] = 18;
        return fault != Fault::Extract;
    };
    const bool success = media_provision::provision(session, fs, download, verify, extract);
    assert(downloads == 2);
    if (fault == Fault::Offline || fault == Fault::Interrupted) assert(!verifications);
    if (!verifications || fault == Fault::BadPin) assert(!extractions);
    if (fault == Fault::None || fault == Fault::Extract) expected["/vMac.ROM"] = 131072;
    if (fault == Fault::None) expected["/disk1.dsk"] = 512;
    if (fault == Fault::Competing) {
        expected["/vMac.ROM"] = 17;
        expected["/disk1.dsk"] = 18;
    }
    assert(success == (fault == Fault::None));
    assert(fs.files == expected);
    if (fault == Fault::None || fault == Fault::Competing) {
        assert(media_provision::provision(session, fs, download, verify, extract));
        assert(downloads == 2 && fs.files == expected);
    }
}

static void cancelled_before_install()
{
    Volume fs;
    media_provision::Session session;
    assert(!session.cancel() && session.start() && !session.start());

    bool result = media_provision::provision(session, fs,
        [&](const char *path, bool rom) {
            assert(session.running());
            fs.files[path] = rom ? 131072 : 100;
            return true;
        },
        [&](const char *, bool rom) {
            assert(rom);
            assert(session.cancel() && session.cancel());
            return true;
        },
        [](const char *, const char *) { assert(false); return false; });
    assert(!result && fs.files.empty());
    assert(session.active() && !session.running() && !session.start());
    session.release();
    assert(session.start());
    fs.files["/vMac.ROM"] = 42;
    result = media_provision::provision(session, fs,
        [&](const char *path, bool rom) { assert(!rom); fs.files[path] = 100; return true; },
        [](const char *, bool) { return true; },
        [&](const char *, const char *disk) {
            fs.files[disk] = 512;
            assert(session.cancel());
            return true;
        });
    assert(!result && fs.files.size() == 1 && fs.files.at("/vMac.ROM") == 42);
    session.release();
    assert(!session.active());
}

int main()
{
    cancelled_before_install();
    for (auto fault : {Fault::None, Fault::Offline, Fault::Interrupted, Fault::BadPin,
                       Fault::BadSize, Fault::Extract, Fault::Competing})
        check(fault);
}
