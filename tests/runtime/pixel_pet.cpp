#include "pixel_pet.h"
#include <cassert>
int main() {
    PixelPet p;
    p.update(UINT32_MAX-1000);
    p.update(600000);
    assert(p.food==7 && p.fun==7);
    p.care(0); assert(p.food==10);
    p.care(1); assert(p.fun==10 && p.food==9);
    p.care(2); assert(p.asleep);
    p.update(1200000);
    assert(p.food==8 && p.fun==10);
    p.update(100000000);
    assert(!p.food && p.fun==10);
}
