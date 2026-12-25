// The caller owns the handles. The render worker publishes completion only
// after its last display/buffer access, never by mutating its task handle.
void ArduinoAPI_StopRender()
{
    if (!RenderTaskHandle)
        return;
    RenderTaskShouldStop = true;
    xEventGroupSetBits(RenderTaskEventHandle, DrawScreenEvent);
    while (!RenderStopped)
        vTaskDelay(1);
    RenderTaskHandle = nullptr;
}

namespace
{
struct EmulatorSession
{
    ~EmulatorSession()
    {
        ArduinoAPI_StopRender();
        reset_render_state();
        if (FileSystemLock)
            vSemaphoreDelete(FileSystemLock);
        FileSystemLock = nullptr;
        if (DisplayLock)
            vSemaphoreDelete(DisplayLock);
        DisplayLock = nullptr;
        if (RenderTaskEventHandle)
            vEventGroupDelete(RenderTaskEventHandle);
        RenderTaskEventHandle = nullptr;
    }
};
}

EmulatorResult minivmac()
{
    EmulatorSession session;
    RenderTaskEventHandle = xEventGroupCreate();
    if (!RenderTaskEventHandle)
        return EmulatorResult::EventAllocation;
    DisplayLock = xSemaphoreCreateMutex();
    if (!DisplayLock)
        return EmulatorResult::DisplayMutex;
    FileSystemLock = xSemaphoreCreateMutex();
    if (!FileSystemLock)
        return EmulatorResult::FilesystemMutex;

    reset_render_state();
    RenderTaskShouldStop = false;
    RenderStopped = false;
    if (xTaskCreatePinnedToCore(RenderTask, "RenderTask", 4096, nullptr, 0,
                                &RenderTaskHandle, 0) != pdPASS)
    {
        RenderTaskHandle = nullptr;
        return EmulatorResult::RenderWorker;
    }

    prepare_emulator();
    return minivmac_main(0, nullptr) == 0 ? EmulatorResult::Returned
                                        : EmulatorResult::Initialization;
}
