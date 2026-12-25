#pragma once
#include <stdint.h>

// Durations, not zero-sentinel deadlines: safe across millis() rollover.
class RetryDelay
{
public:
    RetryDelay(uint32_t first, uint32_t limit) : first_(first), limit_(limit) {}
    void reset() { delay_ = 0; }
    void failed(uint32_t now)
    {
        failed_at_ = now;
        delay_ = !delay_ ? first_ : (delay_ >= limit_ / 2 ? limit_ : delay_ * 2);
    }
    bool ready(uint32_t now) const { return now - failed_at_ >= delay_; }
    bool retrying() const { return delay_ != 0; }

private:
    uint32_t first_, limit_, failed_at_ = 0, delay_ = 0;
};
