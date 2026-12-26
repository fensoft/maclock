#pragma once
#include "weather_history.h"

struct PressureOutlook
{
    enum State { Unavailable, Learning, Falling, Stable, Rising } state;
    int delta; // Estimated three-hour pressure change, in tenths of hPa.
};

// A local trend indicator, not a meteorological forecast model. Require
// 19 consecutive ten-minute samples; do not treat humidity as pressure.
inline PressureOutlook outlook(const WeatherHistory &log, bool barometer)
{
    using P = PressureOutlook;
    if (!barometer) return {P::Unavailable, 0};
    int sum = 0;
    for (int i = 0; i <= 18; ++i)
    {
        const auto point = log.ago(i);
        if (!point.valid() || point.gauge < 3000 || point.gauge > 12500)
            return {P::Learning, 0};
        sum += (9 - i) * point.gauge;
    }
    // Least squares on x = -9..9: sum(x) = 0, sum(x*x) = 570.
    const int delta = (18 * sum + (sum < 0 ? -285 : 285)) / 570;
    return {delta >= 15 ? P::Rising : delta <= -15 ? P::Falling : P::Stable, delta};
}
