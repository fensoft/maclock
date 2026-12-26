#pragma once
#include <stdint.h>

struct FocusCycle
{
    uint16_t focus = 25, rest = 5, goal = 4, completed = 0;
    uint32_t remaining = 1500000, last = 0;
    bool running = false, onBreak = false;

    void reset() { running = onBreak = false; completed = 0; remaining = focus * 60000UL; }
    void start(uint32_t now)
    {
        if (completed == goal) reset();
        if (!running) { last = now; running = true; }
    }
    bool advance(uint32_t now)
    {
        if (!running) return false;
        uint32_t elapsed = now - last;
        last = now;
        bool changed = false;
        while (elapsed >= remaining)
        {
            elapsed -= remaining;
            if (!onBreak && ++completed >= goal)
            {
                remaining = 0;
                running = false;
                return true;
            }
            onBreak = !onBreak;
            remaining = (onBreak ? rest : focus) * 60000UL;
            changed = true;
        }
        remaining -= elapsed;
        return changed;
    }
};
