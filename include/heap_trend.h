#pragma once
#include <stdint.h>

// Loop-owned, bounded telemetry. A group can span several heaps, so the
// largest/free ratio is an indicator of allocation pressure, not a leak test.
struct HeapTrend
{
    uint32_t count = 0, sampledAt = 0;
    uint32_t available = 0, minimumFree = 0, largest = 0;
    uint32_t initialLargest = 0, lowestLargest = 0, peakFragmentation = 0;
    bool due(uint32_t now) const { return !count || now - sampledAt >= 60000; }
    int32_t largestDelta() const { return int32_t(largest) - int32_t(initialLargest); }
    uint32_t fragmentationPermille() const
    {
        if (!available || largest >= available) return 0;
        return uint64_t(available - largest) * 1000 / available;
    }
    void record(uint32_t now, uint32_t freeBytes, uint32_t minimumBytes, uint32_t block)
    {
        if (!count) initialLargest = lowestLargest = block;
        if (count != UINT32_MAX) ++count;
        sampledAt = now;
        available = freeBytes;
        minimumFree = minimumBytes;
        largest = block;
        if (block < lowestLargest) lowestLargest = block;
        const auto ratio = fragmentationPermille();
        if (ratio > peakFragmentation) peakFragmentation = ratio;
    }
};
