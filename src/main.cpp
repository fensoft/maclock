#include <Arduino.h>

#include "esp32_maclock_hal.h"
#include "maclock_app.h"

// Archive callbacks run synchronously inside WebServer on the loop task.
// The restore + snapshot call chain alone exceeds the SDK's 8 KiB default.
SET_LOOP_TASK_STACK_SIZE(16384);

static Esp32MaclockHal hal;
static MaclockApp app(hal);

void setup()
{
    app.begin();
}

void loop()
{
    app.tick();
    delay(app.idleDelayMs());
}
