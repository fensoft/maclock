#include <cassert>
#include <cstdint>
#include "worker_handoff.h"

static uint32_t tick;
static WorkerHandoff *worker;
static bool locked, stalled;
uint32_t millis() { return tick; }
void vTaskDelay(unsigned)
{
    ++tick;
    if (worker && !locked && !stalled)
        worker->acknowledge();
}

int main()
{
    WorkerHandoff gate;
    assert(gate.pause(false, 5) && !gate.requested()); // Cold boot
    worker = &gate;
    tick = UINT32_MAX - 2;
    locked = true;
    assert(!gate.pause(true, 5) && !gate.requested());
    assert(tick == 2);
    locked = false;
    assert(!gate.acknowledge()); // No late acknowledgement after cancellation
    for (int i = 0; i < 50; ++i)
    {
        assert(gate.pause(true, 5) && gate.requested());
        assert(gate.acknowledge());
        gate.resume();
        stalled = true;
        assert(!gate.pause(true, 5)); // Must not reuse the previous idle signal
        stalled = false;
    }
}
