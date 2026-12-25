#include "maintenance_access.h"
#include <cassert>
int main()
{
    MaintenanceAccess access;
    assert(!access.allowed(0));
    access.unlock(UINT32_MAX - 100);
    assert(access.allowed(0));
    assert(access.allowed(299898));
    assert(!access.allowed(299899));
    assert(!access.allowed(UINT32_MAX - 100));
    access.unlock(10);
    access.lock();
    assert(!access.allowed(11));
}
