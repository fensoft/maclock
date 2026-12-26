#include "pocket_arcade.h"
#include <cassert>
int main()
{
    PocketArcade a;
    a.press(0, 0xfffffff0, 0);
    a.press(1, 0xfffffff5, 0);
    assert(a.mode == PocketArcade::Early);
    a.press(0, 0xfffffff0, 0);
    a.advance(850);
    assert(a.mode == PocketArcade::Go);
    a.press(1, 987, 0);
    assert(a.time == 137 && a.best == 137);
    a.press(2, 2000, 0);
    assert(a.mode == PocketArcade::Reveal);
    a.advance(4500);
    a.press(a.pattern[0], 4550, 1);
    assert(a.level == 2 && a.mode == PocketArcade::Reveal);
    a.advance(8000);
    a.press((a.pattern[0]+1)%3, 8100, 2);
    assert(a.mode == PocketArcade::Lost);
}
