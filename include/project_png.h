#pragma once
#include <stdint.h>
#include <string.h>

namespace ProjectContract {
// Check the complete IHDR dimensions before LVGL narrows them to 16 bits.
// Contract validation bounds each cell and the number of frames/columns.
inline bool matchesAtlas(const uint8_t (&header)[24], uint32_t width,
                         uint32_t height, uint32_t columns, uint32_t frames)
{
    if (!columns || !frames || memcmp(header, "\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16))
        return false;
    auto read32 = [](const uint8_t *p) {
        return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) |
               (uint32_t(p[2]) << 8) | p[3];
    };
    const uint32_t rows = (frames + columns - 1) / columns;
    return read32(header + 16) == width * columns && read32(header + 20) == height * rows;
}
}
