#include <cassert>
#include <cstdint>
#include <cstring>
#include "emulator_regions.h"

int main()
{
    EmulatorRegions<304, 224> regions{};
    uint8_t screen[38 * 224] = {}, display[sizeof(screen)] = {};
    int pixels = 0, windows = 0;
    auto draw = [&](const uint8_t *frame, DirtyRegion area) {
        ++windows;
        pixels += (area.right - area.left) * (area.bottom - area.top);
        for (int y = area.top; y < area.bottom; ++y)
            memcpy(display + y * 38 + area.left / 8, frame + y * 38 + area.left / 8,
                   (area.right - area.left) / 8);
    };
    DirtyRegion full{0, 0, 224, 304, true};
    regions.render(screen, full, false, draw);
    assert(windows == 1 && pixels == 304 * 224);
    pixels = windows = 0;
    regions.render(screen, full, false, draw);
    assert(windows == 0);
    screen[0] = 128;
    screen[sizeof(screen) - 1] = 1;
    regions.render(screen, full, false, draw);
    assert(windows == 2 && pixels <= 128);
    assert(!memcmp(display, screen, sizeof(screen)));
    display[0] = 0;
    regions.render(screen, {0, 0, 1, 1, true}, true, draw);
    assert(display[0] == 128);
    memset(screen, 1, sizeof(screen));
    windows = 0;
    regions.render(screen, full, false, draw);
    assert(windows == 1 && !memcmp(display, screen, sizeof(screen)));
}
