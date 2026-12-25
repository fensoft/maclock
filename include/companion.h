#pragma once
#include <ArduinoJson.h>
#include <Preferences.h>
#include "floppy_edge.h"

class MaclockApp;

// All public entry points run on the application loop, including HTTP routes.
class Companion
{
public:
    explicit Companion(MaclockApp &owner) : app(owner) {}
    void begin();
    void tick(uint32_t now, bool floppy, bool available);

private:
    MaclockApp &app;
    Preferences store;
    bool writable = false;
    FloppyEdge sensor;
    JsonDocument rules;

    bool configure(const String &key, JsonDocument &data, bool write);
    bool save(const char *key, const JsonDocument &data);
    void action(const char *name);
};
