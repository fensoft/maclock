#include <Arduino.h>

#include "esp32_maclock_hal.h"
#include "maclock_app.h"

// Archive callbacks run synchronously inside WebServer on the loop task.
// The restore + snapshot call chain alone exceeds the SDK's 8 KiB default.
SET_LOOP_TASK_STACK_SIZE(16384);

static Esp32MaclockHal hal;
static MaclockApp &application()
{
    // Arduino has initialized PSRAM by setup(). Keep the service graph in
    // internal RAM, but allocate its large, loop-only view state in PSRAM.
    static MaclockApp app(hal);
    return app;
}

void setup()
{
    heap_caps_malloc_extmem_enable(0);
    application().begin();
}

void loop()
{
    auto &app = application();
    app.tick();
    delay(app.idleDelayMs());
}
