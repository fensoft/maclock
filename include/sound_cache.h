#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Root effects change only across reboot. Never retain editable downloads or
// project sounds. The audio worker owns all entries for the playback lifetime.
class SoundCache
{
public:
    struct Entry
    {
        const char *path;
        uint8_t *data = nullptr;
        size_t size = 0;
    };

    SoundCache() = default;
    SoundCache(const SoundCache &) = delete;
    SoundCache &operator=(const SoundCache &) = delete;
    ~SoundCache()
    {
        for (auto &entry : entries_) free(entry.data);
    }

    template<class Open, class Allocate>
    void preload(Open open, Allocate allocate)
    {
        size_t remaining = 128 * 1024;
        for (const auto &entry : entries_) remaining -= entry.size;
        for (auto &entry : entries_)
        {
            if (entry.data) continue;
            auto file = open(entry.path);
            const size_t size = file ? file.size() : 0;
            if (!size || size > remaining || size > 80 * 1024) continue;
            auto *data = static_cast<uint8_t *>(allocate(size));
            if (!data) continue;
            if (file.read(data, size) != size)
            {
                free(data);
                continue;
            }
            entry.data = data;
            entry.size = size;
            remaining -= size;
        }
    }

    const Entry *find(const char *path) const
    {
        for (const auto &entry : entries_)
            if (entry.data && !strcmp(path, entry.path)) return &entry;
        return nullptr;
    }

private:
    Entry entries_[3] = {{"/startup.mp3"}, {"/quack.mp3"}, {"/floppy.mp3"}};
};
