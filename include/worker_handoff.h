#pragma once

#include <atomic>
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Single requesting loop, single worker. The worker may acknowledge only at
// a lock-free checkpoint and must skip work for as long as it reports idle.
class WorkerHandoff
{
public:
    bool pause(bool started, uint32_t timeout_ms = 1000)
    {
        if (!started)
            return true;
        const uint32_t start = millis();
        state_ = Requested;
        while (state_ != Idle)
        {
            if (millis() - start >= timeout_ms)
            {
                resume();
                return false;
            }
            vTaskDelay(1);
        }
        return true;
    }

    bool requested() const { return state_ != Running; }
    void resume() { state_ = Running; }

    bool acknowledge()
    {
        uint32_t expected = Requested;
        return state_.compare_exchange_strong(expected, Idle) || expected == Idle;
    }

private:
    enum : uint32_t { Running, Requested, Idle };
    std::atomic<uint32_t> state_{Running};
};
