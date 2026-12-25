#pragma once
#include <stdint.h>

// ESP32 LittleFS allocates 4 KiB blocks. Count old files in usedBytes,
// not again here: rename retains their existing blocks until commit.
struct AssetBudget
{
    uint64_t required = 8 * 4096; // GC and metadata headroom
    uint64_t journal = 0;
    static uint64_t rounded(uint64_t bytes)
    {
        return ((bytes + 4079) / 4080) * 4096; // allow CTZ links
    }
    void add(uint32_t bytes, uint32_t recordSize)
    {
        required += rounded(bytes) + 256; // names and backup entries
        journal += recordSize;
    }
    void directory() { required += 8192; }
    uint64_t peak() const { return required + rounded(journal); }
};

struct AssetRetry
{
    uint8_t failures = 0;
    uint32_t next = 0;
    bool due(uint32_t now) const
    {
        return !failures || (failures < 3 && static_cast<int32_t>(now - next) >= 0);
    }
    void failed(uint32_t now)
    {
        if (failures < 3) ++failures;
        next = now + (30000U << (failures - 1));
    }
};
