#ifdef NDEBUG
#undef NDEBUG
#endif
#include <freertos/task.h>
#include <cassert>
#include <atomic>
#include <thread>
#include <chrono>
int main()
{
    std::atomic<int> calls{0};
    for (unsigned i = 0; i < 80; ++i)
    {
        auto worker = [](void *count) {
            ++*static_cast<std::atomic<int> *>(count);
            vTaskDelete(nullptr);
        };
        assert(xTaskCreatePinnedToCore(worker, "test", 0, &calls, 0, nullptr, 0) == pdPASS);
    }
    for (int i = 0; i < 2000 && maclock_local_reap_tasks(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    assert(calls == 80 && maclock_local_reap_tasks() == 0);
    maclock_local_freertos_shutdown();
}
