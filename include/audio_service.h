#pragma once

#include "worker_handoff.h"
#include "audio_mailbox.h"

#include <AudioFileSourceLittleFS.h>
#ifndef MACLOCK_LOCAL
#include <AudioFileSource.h>
#endif
#include <AudioGeneratorMP3.h>

#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

class DisplayService;

class AudioService
{
public:
    explicit AudioService(DisplayService &display);

    void begin();
    bool startTask();
    bool suspendTask();
    void resumeTask();

    bool play(
        const char *path, uint8_t volume,
        bool preload_to_memory = false);
    void setVolume(uint8_t volume);
    void stop();
    bool takeFinished();
    bool running();

private:
    static void taskEntry(void *context);
    void runTask();
    void deletePlayback();
    bool startPlayback(const char *path, uint8_t volume, bool preload_to_memory);

    DisplayService &display_;
#ifndef MACLOCK_LOCAL
    AudioFileSource *file_ = nullptr;
#else
    AudioFileSourceLittleFS *file_ = nullptr;
#endif
    uint8_t *preloaded_data_ = nullptr;
    AudioGeneratorMP3 *decoder_ = nullptr;
    AudioMailbox commands_;
    WorkerHandoff handoff_;
    TaskHandle_t task_handle_ = nullptr;
};

void bind_audio_preview(AudioService &audio);
bool audio_preview_play(const char *path, uint8_t volume);
