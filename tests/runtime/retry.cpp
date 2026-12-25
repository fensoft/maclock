#include <initializer_list>
#include "retry_delay.h"
#include <cassert>
int main()
{
    RetryDelay weather(30000, 900000), ntp(30000, 900000);
    uint32_t now = UINT32_MAX-900;
    assert(weather.ready(now));
    for (uint32_t gap : {30000u,60000u,120000u,240000u,480000u,900000u,900000u})
    {
        weather.failed(now);
        assert(ntp.ready(now) && !weather.ready(now+gap-1));
        now += gap;
        assert(weather.ready(now));
    }
    weather.reset();
    weather.failed(now);
    assert(weather.ready(now+30000));
}
