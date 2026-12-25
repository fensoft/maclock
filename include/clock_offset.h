#pragma once

#include <stdint.h>

// Saved offsets alone are not evidence of the current city's DST period.
inline bool clock_offset_fresh(uint32_t now, uint32_t updated, uint32_t lifetime)
{
    return updated != 0 && now - updated < lifetime;
}
