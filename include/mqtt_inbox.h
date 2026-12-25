#pragma once
#include <Arduino.h>

// MQTT callbacks run synchronously inside the client. Never dispatch commands
// there: publishing from a callback can recursively enter the transport.
class MqttInbox
{
public:
    struct Frame { String topic; String payload; };
    static constexpr size_t capacity = 8;

    bool push(const String &topic, const String &payload)
    {
        if (count_ == capacity || topic.length() >= 80 || payload.length() > 768)
            return false;
        Frame &slot = frames_[(first_ + count_) % capacity];
        slot.topic = topic;
        slot.payload = payload;
        if (slot.topic.length() != topic.length() || slot.payload.length() != payload.length())
            return false;
        ++count_;
        return true;
    }

    bool pop(Frame &frame)
    {
        if (!count_) return false;
        frame = frames_[first_];
        first_ = (first_ + 1) % capacity;
        --count_;
        return true;
    }

    void clear() { first_ = count_ = 0; }

private:
    Frame frames_[capacity];
    size_t first_ = 0;
    size_t count_ = 0;
};
