#include "loop_budget.h"
#include <cassert>
int main()
{
    assert(loop_idle_ms(0, false) == 1);
    assert(loop_idle_ms(2, false) == 2);
    assert(loop_idle_ms(33, false) == 5);
    assert(loop_idle_ms(UINT32_MAX, false) == 5);
    assert(loop_idle_ms(33, true) == 1);
}
