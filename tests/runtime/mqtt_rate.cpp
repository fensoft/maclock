#include "mqtt_rate.h"
#include <cassert>
int main()
{
    MqttRate rate;
    rate.connected(UINT32_MAX-100);
    assert(rate.canPublish(UINT32_MAX-100, true));
    rate.published(UINT32_MAX-100, true);
    assert(!rate.canPublish(0, true));
    assert(rate.canPublish(149, true));
    assert(!rate.canPublish(149, false));
    assert(rate.canPublish(29900, false));
    rate.published(29900, false);
    assert(!rate.canPublish(29901, true));
    assert(rate.canPublish(31900, true));
    rate.failed(32000);
    assert(!rate.mayConnect(32999) && rate.mayConnect(33000));
    rate.connected(33001);
    rate.failed(33100);
    assert(!rate.mayConnect(34100));
    rate.connected(35100);
    rate.stable(65100);
    rate.failed(65101);
    assert(rate.mayConnect(66101));
}
