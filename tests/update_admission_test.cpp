#ifdef NDEBUG
#undef NDEBUG
#endif
#include "update_admission.h"
#include <cassert>
int main()
{
    UpdateAdmission gate;
    auto first = gate.reserve(false, false);
    assert(first && !gate.reserve(false, false));
    gate.finish(first); // task creation failure or immediate completion
    auto second = gate.reserve(false, false);
    gate.finish(first);
    assert(second && gate.owner == second);
    gate.finish(second);
    assert(!gate.reserve(false, true) && !gate.reserve(true, false));
    assert(gate.reserve(false, false));
}
