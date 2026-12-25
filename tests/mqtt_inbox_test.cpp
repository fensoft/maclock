#ifdef NDEBUG
#undef NDEBUG
#endif
#include "mqtt_inbox.h"
#include <cassert>
int main()
{
    MqttInbox inbox;
    MqttInbox::Frame item;
    for (int pass = 0; pass < 3; ++pass)
    {
        for (size_t i = 0; i < MqttInbox::capacity; ++i)
            assert(inbox.push("control", String(static_cast<unsigned>(i))));
        assert(!inbox.push("overflow", "extra"));
        for (size_t i = 0; i < MqttInbox::capacity; ++i)
            assert(inbox.pop(item) && item.payload == String(static_cast<unsigned>(i)));
        assert(!inbox.pop(item));
    }
    assert(inbox.push("timer", "start"));
    inbox.clear();
    assert(!inbox.pop(item));
}
