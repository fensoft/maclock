#pragma once

#include <stdint.h>

static constexpr uint8_t kBrightnessMax = 12;

static inline uint8_t brightness_to_pwm(int level)
{
    static constexpr uint8_t curve[kBrightnessMax + 1] = {
        0, 8, 13, 21, 32, 46, 63, 84, 109, 139, 173, 212, 255};

    if (level < 0)
        level = 0;
    if (level > kBrightnessMax)
        level = kBrightnessMax;
    return curve[level];
}

// Resolve all sources before writing the shared PWM channel. User wake has
// priority over the sunrise ramp, which overrides the clock-only night mode.
inline uint8_t display_pwm(int level, bool awake, bool off, bool dimmed,
                           bool sunrise, uint32_t elapsed_ms)
{
    if (awake) return 255;
    if (sunrise) return elapsed_ms >= 60000 ? 255 : 16 + 239U * elapsed_ms / 60000U;
    if (off) return 0;
    return brightness_to_pwm(dimmed && level > 1 ? 1 : level);
}
