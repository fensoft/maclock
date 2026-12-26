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

    JsonDocument rotation;
    String activeFace;
    uint32_t checkedFace = 0;
    void rotate(uint32_t now);
public:
    const char *face() const { return activeFace.c_str(); }
private:
    bool configure(const String &key, JsonDocument &data, bool write);
    bool save(const char *key, const JsonDocument &data);
    void action(const char *name);
};
