#ifdef NDEBUG
#undef NDEBUG
#endif
#include "update_admission.h"
#include <cassert>
int main()
{
    struct {
        bool recovery_ok = true, pending_verify = false;
        struct { bool reboot_required = false, busy = false; } snapshot;
    } state;
    UpdateAdmission gate;
    auto first = gate.reserve(state);
    assert(first && !gate.reserve(state));
    gate.finish(first); // task creation failure or immediate completion
    auto second = gate.reserve(state);
    gate.finish(first);
    assert(second && gate.owner == second);
    gate.finish(second);
    state.snapshot.reboot_required = true;
    assert(!gate.reserve(state));
    state.snapshot.reboot_required = false;
    state.snapshot.busy = true;
    assert(!gate.reserve(state));
    state.snapshot.busy = false;
    gate.sequence = UINT32_MAX;
    assert(gate.reserve(state));
}
