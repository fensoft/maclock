#pragma once
#include <stddef.h>

// Map pre-enqueue depth onto Mini vMac's existing once-a-second governor.
// Leave 1–3 spare blocks alone so normal scheduler jitter doesn't change
// emulated time. At either extreme the governor corrects by just one tick.
static inline unsigned pcm_feedback_blocks(size_t depth, size_t block, unsigned target)
{
    if (depth < block) return target - 1;
    if (depth >= (target + 1) * block) return target + 1;
    return target;
}
