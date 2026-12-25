#pragma once
#include <stddef.h>
#include <stdint.h>

// Write reports bytes accepted, zero for temporary backpressure, -1 on
// disconnect. Stall timeout resets only after actual forward progress.
template<class Write, class Check, class Clock, class Wait>
bool transferBytes(const uint8_t *bytes, size_t remaining, Write write,
                   Check check, Clock clock, Wait wait)
{
    uint32_t progress = clock();
    while (remaining)
    {
        if (!check()) return false;
        const size_t count = remaining > 1024 ? 1024 : remaining;
        const int sent = write(bytes, count);
        if (sent < 0 || size_t(sent) > count) return false;
        if (!sent)
        {
            if (uint32_t(clock() - progress) >= 12000) return false;
            wait();
            continue;
        }
        remaining -= sent;
        bytes += sent;
        progress = clock();
    }
    return true;
}
