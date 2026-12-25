#pragma once

#include <atomic>
#include <cstdint>
#include <cstddef>
#include <cstdio>

namespace media_provision {

// Only the worker releases its reservation after closing all files. A
// rename already admitted at cancellation may finish; no later one may start.
class Session
{
public:
    bool start()
    {
        Phase expected = Phase::Idle;
        return phase_.compare_exchange_strong(expected, Phase::Running);
    }
    bool active() const { return phase_ != Phase::Idle; }
    bool running() const { return phase_ == Phase::Running; }
    bool cancel()
    {
        Phase current = phase_.load();
        while (current != Phase::Idle)
            if (current == Phase::Cancelling ||
                phase_.compare_exchange_weak(current, Phase::Cancelling))
                return true;
        return false;
    }
    void release() { phase_ = Phase::Idle; }

    template<class Volume>
    bool publish(Volume &fs, const char *path, const char *target)
    {
        Phase expected = Phase::Running;
        if (!phase_.compare_exchange_strong(expected, Phase::Publishing)) return false;
        const bool ok = !fs.exists(target) && fs.rename(path, target);
        expected = Phase::Publishing;
        phase_.compare_exchange_strong(expected, Phase::Running);
        return ok;
    }

private:
    enum class Phase : uint32_t { Idle, Running, Publishing, Cancelling };
    std::atomic<Phase> phase_{Phase::Idle};
};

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

    bool install(Session &session, const char *target, bool rom)
    {
        auto file = fs_.open(path_, "r");
        const size_t size = file ? file.size() : 0;
        file.close();
        if (rom ? size != 128U * 1024U : (!size || size % 512U)) return false;
        if (!session.publish(fs_, path_, target)) return false;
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
bool provision(Session &session, Volume &fs, Download download, Verify verify, Extract extract)
{
    if (!session.running()) return false;
    bool ok = true;
    if (!fs.exists("/vMac.ROM"))
    {
        Scratch<Volume> rom(fs);
        ok = *rom.path() && download(rom.path(), true) && session.running() &&
             verify(rom.path(), true) && rom.install(session, "/vMac.ROM", true);
    }
    if (!session.running()) return false;
    if (!fs.exists("/disk1.dsk"))
    {
        Scratch<Volume> archive(fs);
        if (!*archive.path() || !download(archive.path(), false) || !session.running() ||
            !verify(archive.path(), false) || !session.running())
            return false;
        Scratch<Volume> disk(fs);
        if (!*disk.path() || !extract(archive.path(), disk.path()) ||
            !disk.install(session, "/disk1.dsk", false))
            return false;
    }
    return ok;
}
} // namespace media_provision
