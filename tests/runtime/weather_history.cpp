#include "weather_history.h"
#include <cassert>
int main()
{
    WeatherHistory log;
    const uint32_t first = UINT32_MAX-400;
    assert(log.size() == 0 && !log.ago(0).valid());
    log.sample(first, true, -2.35f, 1012.8f);
    assert(log.size() == 1 && log.ago(0).temperature == -24);
    log.sample(first+1000, true, 10, 1020);
    assert(log.size() == 1 && log.ago(0).gauge == 10200);
    log.sample(first+3*log.step, true, 13, 1000);
    assert(log.size()==4 && log.ago(3).temperature==100);
    assert(!log.ago(1).valid() && !log.ago(2).valid());
    log.sample(first+3*log.step+1, false, 0, 0);
    assert(!log.ago(0).valid());
    for (unsigned i=4; i<200; ++i) log.sample(first+i*log.step, true, 20, 900+i);
    assert(log.size()==144 && log.ago(143).gauge==9560 && log.ago(0).gauge==10990);
    log.sample(first+500*log.step, true, 25, 45);
    assert(log.ago(0).gauge==450 && !log.ago(1).valid());
    log.sample(first+501*log.step, true, 20000, 1040);
    assert(!log.ago(0).valid());
}
