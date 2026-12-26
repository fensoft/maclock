#pragma once
#include <stdint.h>

// One slot per ten minutes of elapsed time. The newest slot follows the
// current sensor. Missing slots stay blank; a gap is never interpolated.
class WeatherHistory
{
public:
    static constexpr unsigned capacity = 144;
    static constexpr uint32_t step = 600000;
    struct Point
    {
        int16_t temperature = INT16_MIN;
        int16_t gauge = 0;
        bool valid() const { return temperature != INT16_MIN; }
    };

    unsigned size() const { return count_; }
    Point ago(unsigned n) const
    {
        return n < count_ ? points_[(head_ + capacity - n) % capacity] : Point{};
    }
    void sample(uint32_t now, bool valid, float temperature, float gauge)
    {
        if (!count_) { boundary_ = now; count_ = 1; }
        uint32_t elapsed = (now - boundary_) / step;
        boundary_ += elapsed * step;
        if (elapsed > capacity) elapsed = capacity;
        for (unsigned i = 0; i < elapsed; ++i)
        {
            head_ = (head_ + 1) % capacity;
            if (count_ < capacity) ++count_;
            points_[head_] = {};
        }
        // WeatherService already excludes non-finite readings before setting valid.
        if (!valid || temperature < -100 || temperature > 150 || gauge < 0 || gauge > 1500)
            points_[head_] = {};
        else points_[head_] = {tenths(temperature), tenths(gauge)};
    }
private:
    static int16_t tenths(float value)
    {
        return int16_t(value * 10 + (value < 0 ? -0.5f : 0.5f));
    }
    Point points_[capacity]{};
    unsigned head_ = 0, count_ = 0;
    uint32_t boundary_ = 0;
};
