#pragma once

#include <cstddef>
#include <cstdio>

namespace media_provision {

// Only the provisioning worker can write this private namespace. Skip
// occupied names, including leftovers from an interrupted older request.
template<class Volume>
class Scratch
{
public:
    explicit Scratch(Volume &volume) : fs_(volume)
    {
        for (unsigned i = 0; i < 16; ++i)
        {
            std::snprintf(path_, sizeof(path_), "/.maclock-media-%u.tmp", i);
            if (!fs_.exists(path_)) return;
        }
        path_[0] = 0;
    }

    Scratch(const Scratch &) = delete;
    Scratch &operator=(const Scratch &) = delete;
    ~Scratch() { if (*path_ && fs_.exists(path_)) fs_.remove(path_); }

    const char *path() const { return path_; }

    bool install(const char *target, bool rom)
    {
        auto file = fs_.open(path_, "r");
        const size_t size = file ? file.size() : 0;
        file.close();
        if (rom ? size != 128U * 1024U : (!size || size % 512U)) return false;
        if (fs_.exists(target) || !fs_.rename(path_, target)) return false;
        path_[0] = 0;
        return true;
    }

private:
    Volume &fs_;
    char path_[32]{};
};

// Download, verify and extract are injected so host fixtures never need
// live media. No unverified ZIP is parsed and no current file is replaced.
template<class Volume, class Download, class Verify, class Extract>
bool provision(Volume &fs, Download download, Verify verify, Extract extract)
{
    bool ok = true;
    if (!fs.exists("/vMac.ROM"))
    {
        Scratch<Volume> rom(fs);
        ok = *rom.path() && download(rom.path(), true) && verify(rom.path(), true) &&
             rom.install("/vMac.ROM", true);
    }
    if (!fs.exists("/disk1.dsk"))
    {
        Scratch<Volume> archive(fs);
        if (!*archive.path() || !download(archive.path(), false) || !verify(archive.path(), false))
            return false;
        Scratch<Volume> disk(fs);
        if (!*disk.path() || !extract(archive.path(), disk.path()) || !disk.install("/disk1.dsk", false))
            return false;
    }
    return ok;
}
} // namespace media_provision
