#pragma once
#include <stdint.h>
#include <string>

class MaclockApp;

// Single, read-only WebSocket peer. The loop never waits for a client.
class LiveStream
{
public:
    uint16_t open(uint32_t now);
    void tick(MaclockApp &app, uint32_t now);
    void stop();

private:
    void drop();
    intptr_t listener = -1, client = -1;
    uint16_t port = 0;
    uint32_t activity = 0, progress = 0, last = 0;
    bool upgraded = false, closing = false;
    std::string input, output;
};
