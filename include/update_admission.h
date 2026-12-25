#pragma once
#include <stdint.h>

// Caller holds the state mux. The creator never publishes a task handle:
// a worker may already have completed by the time xTaskCreate returns.
struct UpdateAdmission
{
    uint32_t sequence = 0, owner = 0;
    uint32_t reserve(bool busy, bool reboot)
    {
        if (owner || busy || reboot) return 0;
        if (++sequence == 0) ++sequence;
        return owner = sequence;
    }
    void finish(uint32_t generation)
    {
        if (owner == generation) owner = 0;
    }
};
