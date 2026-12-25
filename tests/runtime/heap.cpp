#include "heap_trend.h"
#include <cassert>
int main()
{
    HeapTrend trend;
    assert(trend.due(UINT32_MAX-200));
    trend.record(UINT32_MAX-200, 2000, 1700, 1600);
    assert(trend.fragmentationPermille() == 200);
    assert(!trend.due(500) && trend.due(60000));
    trend.record(60000, 2000, 1300, 1000);
    assert(trend.largestDelta() == -600 && trend.lowestLargest == 1000);
    assert(trend.peakFragmentation == 500);
    trend.record(120000, 2500, 1300, 2300);
    assert(trend.largestDelta() == 700 && trend.lowestLargest == 1000);
    assert(trend.peakFragmentation == 500 && trend.count == 3);
    trend.record(180000, 0, 0, 0);
    assert(!trend.fragmentationPermille() && trend.lowestLargest == 0);
}
