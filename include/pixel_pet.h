#pragma once
#include <stdint.h>

struct PixelPet
{
    int food = 8, fun = 8;
    bool asleep = false, started = false;
    uint32_t last = 0;
    void update(uint32_t now)
    {
        if (!started) { last = now; started = true; }
        const int steps = (now - last) / 600000U;
        last += steps * 600000U;
        food = food > steps ? food - steps : 0;
        if (!asleep) fun = fun > steps ? fun - steps : 0;
    }
    void care(unsigned action)
    {
        if (action == 2) { asleep = !asleep; return; }
        asleep = false;
        if (!action) food = food < 7 ? food + 3 : 10;
        else if (food) { --food; fun = fun < 7 ? fun + 3 : 10; }
    }
};
