#pragma once
#include <stdint.h>

// Caller holds the state mux. The creator never publishes a task handle:
// a worker may already have completed by the time xTaskCreate returns.
struct UpdateAdmission
{
    uint32_t sequence = 0, owner = 0;
    template<class State>
    bool available(const State &state) const
    {
        return !owner && state.recovery_ok && !state.pending_verify &&
               !state.snapshot.busy && !state.snapshot.reboot_required;
    }

    template<class State>
    uint32_t reserve(const State &state, bool blocked = false)
    {
        if (blocked || !available(state)) return 0;
        if (++sequence == 0) ++sequence;
        return owner = sequence;
    }
    void finish(uint32_t generation)
    {
        if (owner == generation) owner = 0;
    }
};
