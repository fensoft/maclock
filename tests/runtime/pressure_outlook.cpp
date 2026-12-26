#include "pressure_outlook.h"
#include <cassert>
int main()
{
    WeatherHistory log;
    for (unsigned i=0;i<18;i++) log.sample(i*log.step, true, 20, 1000+i*.2f);
    assert(outlook(log,true).state == PressureOutlook::Learning);
    log.sample(18*log.step,true,20,1003.6f);
    assert(outlook(log,false).state == PressureOutlook::Unavailable);
    auto rising = outlook(log,true);
    assert(rising.state == PressureOutlook::Rising && rising.delta == 36);
    log.sample(19*log.step,false,20,0);
    assert(outlook(log,true).state == PressureOutlook::Learning);
    for (unsigned i=20;i<39;i++) log.sample(i*log.step, true, 20, 1010);
    assert(outlook(log,true).state == PressureOutlook::Stable);
    for (unsigned i=39;i<58;i++) log.sample(i*log.step, true, 20, 1020-(i-39)*.3f);
    assert(outlook(log,true).state == PressureOutlook::Falling);
    log.sample(65*log.step,true,20,1020);
    assert(outlook(log,true).state == PressureOutlook::Learning);
    log.sample(66*log.step,true,20,45);
    assert(outlook(log,true).state == PressureOutlook::Learning);
}
