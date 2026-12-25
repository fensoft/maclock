#pragma once

#include <Arduino.h>
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
#include "heap_trend.h"
#include <esp_heap_caps.h>
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/task.h>

// Fixed space, no allocation or logging in the measured paths. Histogram
// percentiles are upper bounds, clamped to the largest observation.
namespace runtime_metrics
{
enum class Metric : uint8_t
{
    Loop, LoopGap, Feedback, HttpPoll, MqttConnect, Flush, Audio,
    Image, I2c, ArchiveCrc, ArchiveStream, Render, Count
};

constexpr uint32_t edges[] = {
    10, 25, 50, 100, 250, 500, 1000, 2000, 5000, 10000, 16000, 20000,
    33000, 50000, 75000, 100000, 150000, 250000, 500000, 1000000,
    2000000, 5000000, 10000000, UINT32_MAX};

struct Histogram
{
    uint32_t count = 0;
    uint32_t maximum = 0;
    uint32_t bins[sizeof(edges) / sizeof(edges[0])] = {};

    void add(uint32_t duration)
    {
        if (duration > maximum)
            maximum = duration;
        if (count == UINT32_MAX)
            return;
        ++count;
        size_t i = 0;
        while (duration > edges[i])
            ++i;
        ++bins[i];
    }

    uint32_t percentile(unsigned percentage) const
    {
        const uint32_t rank = (uint64_t(count) * percentage + 99) / 100;
        uint32_t total = 0;
        for (size_t i = 0; i < sizeof(bins) / sizeof(bins[0]); ++i)
        {
            total += bins[i];
            if (total >= rank)
                return edges[i] < maximum ? edges[i] : maximum;
        }
        return maximum;
    }
};

enum class Task : uint8_t { Loop, Input, Audio, Wifi, Render, EmulatorAudio, Count };

struct Counters
{
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    Histogram durations[static_cast<size_t>(Metric::Count)];
    uint32_t stack_free[static_cast<size_t>(Task::Count)] = {};
};

inline Counters &counters()
{
    static Counters data;
    return data;
}

inline void observe(Metric metric, uint32_t duration)
{
    auto &data = counters();
    portENTER_CRITICAL(&data.mux);
    data.durations[static_cast<size_t>(metric)].add(duration);
    portEXIT_CRITICAL(&data.mux);
}

inline Histogram snapshot(Metric metric)
{
    auto &data = counters();
    portENTER_CRITICAL(&data.mux);
    const Histogram result = data.durations[static_cast<size_t>(metric)];
    portEXIT_CRITICAL(&data.mux);
    return result;
}

class Scope
{
public:
    explicit Scope(Metric metric) : metric_(metric), start_(micros()) {}
    void discard() { metric_ = Metric::Count; }
    ~Scope()
    {
        if (metric_ != Metric::Count)
            observe(metric_, micros() - start_);
    }

private:
    Metric metric_;
    uint32_t start_;
};

// Only the UI loop calls these. Keep the oldest unrendered edge when
// multiple events arrive before the display completes a frame.
struct LoopState
{
    bool started = false;
    bool pending = false;
    uint32_t previous = 0;
    uint32_t edge = 0;
};

inline LoopState &loopState()
{
    static LoopState state;
    return state;
}

#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
inline HeapTrend &heapTrend(bool psram)
{
    static HeapTrend trends[2];
    return trends[psram ? 1 : 0];
}

inline void sampleHeap(uint32_t now, bool psram)
{
    auto &trend = heapTrend(psram);
    if (!trend.due(now)) return;
    multi_heap_info_t info{};
    const auto pool = psram ? MALLOC_CAP_SPIRAM : MALLOC_CAP_INTERNAL;
    heap_caps_get_info(&info, pool | MALLOC_CAP_8BIT);
    trend.record(now, info.total_free_bytes, info.minimum_free_bytes, info.largest_free_block);
}
#endif

inline void beginLoop()
{
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
    const uint32_t ms = millis();
    sampleHeap(ms, false);
    sampleHeap(ms, true);
#endif
    auto &state = loopState();
    const uint32_t now = micros();
    if (state.started)
        observe(Metric::LoopGap, now - state.previous);
    state.previous = now;
    state.started = true;
}

inline void input(uint32_t timestamp)
{
    auto &state = loopState();
    if (!state.pending)
    {
        state.edge = timestamp;
        state.pending = true;
    }
}

inline void visible()
{
    auto &state = loopState();
    if (state.pending)
    {
        observe(Metric::Feedback, micros() - state.edge);
        state.pending = false;
    }
}

// Read only from the current task; never retain or inspect retired handles.
inline void sampleStack(Task task, bool final = false)
{
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
    static uint32_t last[static_cast<size_t>(Task::Count)] = {};
    const size_t index = static_cast<size_t>(task);
    const uint32_t now = millis();
    if (!final && last[index] && now - last[index] < 30000)
        return;
    last[index] = now;
    const uint32_t free_bytes = uxTaskGetStackHighWaterMark(nullptr);
    auto &data = counters();
    portENTER_CRITICAL(&data.mux);
    uint32_t &low = data.stack_free[index];
    if (!low || low > free_bytes)
        low = free_bytes;
    portEXIT_CRITICAL(&data.mux);
#else
    (void)task;
    (void)final;
#endif
}
} // namespace runtime_metrics
