#pragma once
#include <stdint.h>

class FloppyEdge
{
    bool ready = false;
    bool last = false;
    bool candidate = false;
    uint32_t changed = 0;

public:
    bool changedTo(uint32_t now, bool floppy, bool available)
    {
        // Do not turn a boot, return from emulation or alert dismissal into an edge.
        if (!available || !ready)
        {
            ready = available;
            last = candidate = floppy;
            changed = now;
            return false;
        }
        if (candidate != floppy)
        {
            candidate = floppy;
            changed = now;
        }
        if (candidate != last && now - changed >= 80)
        {
            last = candidate;
            return true;
        }
        return false;
    }
};
