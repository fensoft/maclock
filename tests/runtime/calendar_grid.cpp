#include "calendar_grid.h"
#include <cassert>
int main()
{
    CalendarGrid g;
    g.go(2000, 1);
    assert(g.first() == 5 && g.days() == 31);
    g.step(-1);
    assert(g.year() == 2000 && g.month() == 1);
    g.go(2024, 2);
    assert(g.days() == 29 && g.first() == 3 && g.dayAt(31) == 29);
    assert(!g.dayAt(2) && !g.dayAt(32));
    g.go(2026, 2);
    assert(g.days() == 28 && g.first() == 6);
    g.go(2026, 12);
    g.step(1);
    assert(g.month() == 1 && g.year() == 2027 && g.first() == 4);
    for (int i = 0; i < 1200; ++i)
    {
        g.go(2000+i/12, 1+i%12);
        assert(g.first()+g.days() <= 42);
        int next = (g.first()+g.days())%7;
        g.step(1);
        if (i < 1199) assert(g.first() == next);
        else assert(g.year() == 2099 && g.month() == 12);
    }
}
