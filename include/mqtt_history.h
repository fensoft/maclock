#pragma once
#include "mqtt_service.h"

// Independent from the one-current, one-pending delivery queue. Reviewing a
// message must neither dismiss a current alarm nor promote a pending alert.
class MqttHistory
{
public:
    struct Entry
    {
        MqttMessage message;
        uint32_t serial = 0;
        bool read = false;
    };

    void add(const MqttMessage &message)
    {
        first = (first + capacity - 1) % capacity;
        if (++sequence == 0) ++sequence;
        entries[first] = {message, sequence, false};
        if (count < capacity) ++count;
    }
    const Entry *at(unsigned index) const
    {
        return index < count ? &entries[(first + index) % capacity] : nullptr;
    }
    bool mark(uint32_t serial)
    {
        for (unsigned i = 0; i < count; ++i)
            if (at(i)->serial == serial)
            {
                entries[(first + i) % capacity].read = true;
                return true;
            }
        return false;
    }
    void acknowledge(const char *id)
    {
        for (unsigned i = 0; i < count; ++i)
            if (!strcmp(at(i)->message.id, id)) { mark(at(i)->serial); return; }
    }
    unsigned unread() const
    {
        unsigned result = 0;
        for (unsigned i = 0; i < count; ++i) result += !at(i)->read;
        return result;
    }
    unsigned size() const { return count; }
    void clear() { first = count = 0; }

private:
    static constexpr unsigned capacity = 8;
    Entry entries[capacity];
    unsigned first = 0, count = 0;
    uint32_t sequence = 0;
};
