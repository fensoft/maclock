#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstring>
#include <thread>
#include <vector>
#include "minivmac/ArduinoAPI.h"
#include "emulator_session.h"

// Run the same session startup, rollback, stop fence and cache code as firmware.
static int stage, fail, resources, waits, runs;
static int *RenderTaskEventHandle, *DisplayLock, *FileSystemLock, *RenderTaskHandle;
static int slots[4];
static int *acquire()
{
    ++stage;
    return stage == fail ? nullptr : &slots[resources++];
}
static int *xEventGroupCreate() { return acquire(); }
static int *xSemaphoreCreateMutex() { return acquire(); }
static void release(int *p) { assert(p == &slots[--resources]); }
static void vSemaphoreDelete(int *p) { release(p); }
static void vEventGroupDelete(int *p) { release(p); }
static constexpr int pdPASS = 1, DrawScreenEvent = 1, portMAX_DELAY = -1;
static std::atomic<bool> RenderTaskShouldStop, RenderStopped;
static void RenderTask(void *) {}
static int xTaskCreatePinnedToCore(void (*)(void *), const char *, int, void *, int, int **out, int)
{
    *out = acquire();
    return *out ? pdPASS : 0;
}
static void xEventGroupSetBits(int *, int) { assert(RenderTaskShouldStop); }
static void vTaskDelay(int)
{
    // A final frame can outlast the old forced deletion deadline.
    assert(resources == 4 && RenderTaskShouldStop);
    if (++waits == 700)
    {
        release(RenderTaskHandle);
        RenderStopped = true;
    }
}
static void reset_render_state() {}
static void prepare_emulator() { ++runs; }
int minivmac_main(int, char **)
{
    ArduinoAPI_StopRender();
    assert(RenderStopped && resources == 3);
    return fail == 5 ? 1 : 0;
}
#include "../../src/minivmac_session.inc"

namespace fs {
enum SeekMode { SeekSet };
struct File
{
    uint8_t bytes[12500];
    size_t pos;
    bool seek(size_t at, SeekMode) { pos = at; return at <= sizeof(bytes); }
    size_t read(uint8_t *dst, size_t n)
    {
        n = std::min(n, sizeof(bytes) - pos);
        memcpy(dst, bytes + pos, n);
        pos += n;
        return n;
    }
    size_t write(const uint8_t *src, size_t n)
    {
        n = std::min(n, sizeof(bytes) - pos);
        memcpy(bytes + pos, src, n);
        pos += n;
        return n;
    }
};
}
static void xSemaphoreTake(int *, int) {}
static void xSemaphoreGive(int *) {}
#include "../../src/minivmac_disk.inc"

int main()
{
    for (fail = 1; fail <= 55; ++fail)
    {
        stage = waits = runs = 0;
        const auto result = minivmac();
        assert(static_cast<int>(result) == (fail <= 5 ? fail : 0));
        assert(!resources && !DisplayLock && !FileSystemLock && !RenderTaskEventHandle && !RenderTaskHandle);
        assert(runs == (fail > 4));
        if (runs)
            assert(waits == 700);
    }
    ArduinoFileState state{};
    uint8_t expected[12500], actual[8192];
    for (size_t i = 0; i < sizeof(expected); ++i)
        expected[i] = state.File.bytes[i] = (i * 13 + i / 4096) & 255;
    for (unsigned offset : {0, 4095, 4096, 8190, 12288})
    {
        for (size_t n : {3, 4095, 4096, 6000})
        {
            state.Position = offset;
            size_t count = ArduinoAPI_read(actual, 1, n, &state);
            assert(count == std::min(n, sizeof(expected) - offset));
            assert(!memcmp(expected + offset, actual, count));
        }
        state.Position = offset;
        assert(ArduinoAPI_read(actual, 1, 4, &state) == 4);
        state.Position = offset;
        assert(ArduinoAPI_write("test", 1, 4, &state) == 4);
        memcpy(expected + offset, "test", 4);
        state.Position = offset;
        assert(ArduinoAPI_read(actual, 1, 4, &state) == 4);
        assert(!memcmp(expected + offset, actual, 4));
    }
}
