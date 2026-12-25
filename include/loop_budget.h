#pragma once
#include <stdint.h>

// Bound idle response delay below the 20 ms input scan. A busy view or an
// already due LVGL timer still yields one scheduler tick to other tasks.
inline unsigned loop_idle_ms(uint32_t next_timer_ms, bool interactive)
{
    if (interactive || next_timer_ms < 2) return 1;
    return next_timer_ms > 5 ? 5 : next_timer_ms;
}
