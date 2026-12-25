#include "floppy_edge.h"
#include <cassert>
int main()
{
    FloppyEdge sensor;
    assert(!sensor.changedTo(0, true, true));
    assert(!sensor.changedTo(1, false, true));
    assert(!sensor.changedTo(60, true, true));
    assert(!sensor.changedTo(200, true, true));
    assert(!sensor.changedTo(UINT32_MAX - 45, false, true));
    assert(!sensor.changedTo(33, false, true));
    assert(sensor.changedTo(34, false, true));
    assert(!sensor.changedTo(100, false, true));
    assert(!sensor.changedTo(101, true, true));
    assert(sensor.changedTo(181, true, true));
    assert(!sensor.changedTo(182, false, false));
    assert(!sensor.changedTo(1000, false, true));
    assert(!sensor.changedTo(1200, false, true));
}
