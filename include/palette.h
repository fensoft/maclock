#pragma once
#include <stdint.h>
#include <string.h>

inline int paletteId(const char *mode)
{
    static const char *const names[] = {"classic", "dark", "amber", "green", "paper"};
    for (int i = 0; i < 5; ++i) if (!strcmp(mode, names[i])) return i;
    return -1;
}

inline uint16_t palettePixel(int mode, uint16_t rgb)
{
    if (!mode) return rgb;
    if (mode == 1) return rgb ^ 0xffff;
    const unsigned y = (3 * (rgb >> 11) + 3 * ((rgb >> 5) & 63) + (rgb & 31)) / 10;
    if (mode == 4) return static_cast<uint16_t>(y * 0x0841);
    const unsigned light = 31 - y;
    if (mode == 2) return static_cast<uint16_t>((light << 11) | ((light * 3 / 2) << 5));
    return static_cast<uint16_t>((light << 6) | (light / 3));
}
