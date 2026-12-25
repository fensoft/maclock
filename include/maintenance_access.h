#pragma once
#include <stdint.h>

// Only the hardware UI grants this volatile capability; no HTTP unlock.
class MaintenanceAccess
{
public:
    void unlock(uint32_t now) { granted_ = true; started_ = now; }
    void lock() { granted_ = false; }
    bool allowed(uint32_t now)
    {
        if (granted_ && now - started_ >= 300000U) lock();
        return granted_;
    }

private:
    uint32_t started_ = 0;
    bool granted_ = false;
};
