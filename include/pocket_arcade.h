#pragma once
#include <stdint.h>

struct PocketArcade
{
    enum Mode { Menu, Waiting, Go, Early, Result, Reveal, Recall, Lost, Won } mode = Menu;
    uint32_t since = 0, wait = 0, time = 0, best = 0;
    uint8_t level = 0, cursor = 0, pattern[9] = {};

    void advance(uint32_t now)
    {
        if (mode == Waiting && now - since >= wait) { mode = Go; since = now; }
        if (mode == Reveal && now - since >= 1200U + level * 300U) mode = Recall;
    }

    void press(unsigned key, uint32_t now, uint32_t seed)
    {
        if (mode == Waiting) { mode = Early; return; }
        if (mode == Go)
        {
            time = now - since;
            if (!best || time < best) best = time;
            mode = Result;
            return;
        }
        if (mode == Reveal) return;
        if (mode == Recall)
        {
            if (pattern[cursor++] != key) { mode = Lost; return; }
            if (cursor < level) return;
            if (level == sizeof(pattern)) { mode = Won; return; }
        }
        else if (key == 0)
        {
            since = now;
            wait = 800 + seed % 2700;
            mode = Waiting;
            return;
        }
        else if (key == 2) level = 0;
        else { mode = Menu; return; }
        pattern[level++] = seed % 3;
        since = now;
        cursor = 0;
        mode = Reveal;
    }
};
