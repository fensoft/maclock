#include "focus_cycle.h"
#include <cassert>
int main()
{
    FocusCycle f;
    f.focus = f.rest = 1;
    f.goal = 3;
    f.reset();
    f.start(UINT32_MAX - 999);
    assert(!f.advance(9000) && f.remaining == 50000);
    assert(f.advance(59000) && f.completed == 1 && f.onBreak);
    assert(f.advance(239000) && f.completed == 2 && !f.onBreak);
    assert(f.advance(299000) && !f.running && !f.remaining && f.completed == 3);
    f.start(300000);
    assert(f.running && !f.completed && f.remaining == 60000);
}
