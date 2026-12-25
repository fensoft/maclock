#include "runtime_metrics.h"
#include <cassert>
#include <thread>

static uint32_t tick;
uint32_t micros() { return tick; }

int main()
{
    using namespace runtime_metrics;
    Histogram dist;
    assert(!dist.percentile(95));
    for (unsigned i = 1; i <= 100; ++i)
        dist.add(i <= 50 ? 50 : i <= 95 ? 100000 : i <= 99 ? 250000 : 12345678);
    assert(dist.percentile(50) == 50 && dist.percentile(95) == 100000);
    assert(dist.percentile(99) == 250000 && dist.maximum == 12345678);
    tick = UINT32_MAX - 100;
    beginLoop();
    input(tick);
    {
        Scope timer(Metric::Flush);
        tick += 90;
        input(tick);
        tick += 35;
    }
    visible();
    visible();
    beginLoop();
    for (auto metric : {Metric::Flush, Metric::Feedback, Metric::LoopGap})
    {
        const auto sample = snapshot(metric);
        assert(sample.count == 1 && sample.maximum == 125);
    }
    auto record = []() {
        for (int i = 0; i < 10000; ++i)
            observe(Metric::Audio, 1);
    };
    std::thread a(record), b(record);
    a.join();
    b.join();
    assert(snapshot(Metric::Audio).count == 20000);
    dist.count = UINT32_MAX;
    dist.add(UINT32_MAX);
    assert(dist.count == UINT32_MAX && dist.maximum == UINT32_MAX);
}
