#pragma once

#include <stdint.h>

// Positions are percentages of the free space, not of the entire display.
// This keeps a layer on screen when its dimensions or clock text change.
enum class SaverKind : uint8_t { Clock, Text, Circle, Square };
enum class SaverMotion : uint8_t { Still, Bounce, Horizontal, Vertical };

struct SaverLayer
{
    SaverKind kind;
    SaverMotion motion;
    uint8_t x, y, speed, size;
    char color[8];
    char text[49];
};

struct SaverScene
{
    static constexpr uint8_t capacity = 6;
    char background[8] = "#11142e";
    uint8_t count = 3;
    SaverLayer layers[capacity] = {
        {SaverKind::Circle, SaverMotion::Bounce, 12, 8, 24, 2, "#6554cd", ""},
        {SaverKind::Square, SaverMotion::Horizontal, 75, 72, 32, 0, "#ff9080", ""},
        {SaverKind::Clock, SaverMotion::Bounce, 40, 50, 14, 2, "#fff6cb", ""}};
};
