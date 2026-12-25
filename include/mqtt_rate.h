#pragma once
#include "retry_delay.h"

class MqttRate
{
public:
    bool mayConnect(uint32_t now) const { return retry_.ready(now); }
    void failed(uint32_t now) { retry_.failed(now); }
    void connected(uint32_t now)
    {
        connected_at_ = now;
        first_ = true;
    }
    void stable(uint32_t now)
    {
        // A broker accepting TCP and immediately closing must not reset backoff.
        if (retry_.retrying() && now - connected_at_ >= 30000) retry_.reset();
    }
    bool canPublish(uint32_t now, bool control) const
    {
        const uint32_t minimum = failed_publish_ ? 2000U : (control ? 250U : 30000U);
        return first_ || now - sent_at_ >= minimum;
    }
    void published(uint32_t now, bool success)
    {
        first_ = false;
        failed_publish_ = !success;
        sent_at_ = now;
    }
private:
    RetryDelay retry_{1000, 3600000};
    uint32_t connected_at_ = 0, sent_at_ = 0;
    bool first_ = true, failed_publish_ = false;
};
