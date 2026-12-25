#ifdef NDEBUG
#undef NDEBUG
#endif
#include "boot_health.h"
#include <cassert>
int main()
{
    assert(bootReady(true, true, true, true, true, true));
    assert(!bootReady(false, true, true, true, false, true));
    assert(!bootReady(true, false, true, true, true, true));
    assert(!bootReady(true, true, false, true, true, true));
    assert(!bootReady(true, true, true, false, true, true));
    assert(!bootReady(true, true, true, true, true, false));
    assert(bootReady(true, true, true, true, false, false));
}
