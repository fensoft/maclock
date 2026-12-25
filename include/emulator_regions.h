#pragma once

#include <stdint.h>
#include <string.h>

struct DirtyRegion
{
    int top, left, bottom, right;
    bool valid;
};

// Render-task owned. Expand only changed byte spans in eight-line bands.
// Adjacent identical spans share one SPI window, including a full repaint.
template<int Width, int Height>
class EmulatorRegions
{
    static constexpr int pitch = (Width + 7) / 8;
    uint8_t shadow_[pitch * Height];
    bool initialized_ = false;

public:
    template<class Draw>
    void render(const uint8_t *screen, DirtyRegion area, bool force, Draw draw)
    {
        if (!initialized_)
        {
            initialized_ = true;
            memcpy(shadow_, screen, sizeof(shadow_));
            draw(shadow_, DirtyRegion{0, 0, Height, Width, true});
            return;
        }
        const int first = area.left / 8;
        const int end = (area.right + 7) / 8;
        DirtyRegion pending{};
        for (int top = area.top; top < area.bottom; top += 8)
        {
            const int bottom = top + 8 < area.bottom ? top + 8 : area.bottom;
            int left = end, right = first;
            for (int y = top; y < bottom; ++y)
            {
                for (int x = first; x < end; ++x)
                {
                    const int offset = y * pitch + x;
                    const uint8_t value = screen[offset];
                    if (!force && shadow_[offset] == value) continue;
                    shadow_[offset] = value;
                    if (x < left) left = x;
                    if (x >= right) right = x + 1;
                }
            }
            if (left >= right) continue;
            if (pending.valid && pending.bottom == top &&
                pending.left == left * 8 && pending.right == right * 8)
                pending.bottom = bottom;
            else
            {
                if (pending.valid) draw(shadow_, pending);
                pending = {top, left * 8, bottom, right * 8, true};
            }
        }
        if (pending.valid) draw(shadow_, pending);
    }
};
