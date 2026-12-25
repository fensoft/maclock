#pragma once

enum class EmulatorResult
{
    Returned,
    EventAllocation,
    DisplayMutex,
    FilesystemMutex,
    RenderWorker,
    Initialization,
    Busy
};

EmulatorResult minivmac();
