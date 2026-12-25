#include "runtime_metrics.h"
#include "audio_service.h"
#include <new>

#include "audio_volume.h"
#include "display_service.h"
#include "es8311.h"

#ifndef MACLOCK_LOCAL
#include <AudioFileSourcePROGMEM.h>
#include "sound_cache.h"
#include <LittleFS.h>
#include <esp_heap_caps.h>
#endif

namespace
{
AudioService *g_preview_audio = nullptr;
#ifndef MACLOCK_LOCAL
SoundCache effects;
#endif
}

AudioService::AudioService(DisplayService &display)
    : display_(display)
{
}

void AudioService::begin()
{
    bind_audio_preview(*this);
}

bool AudioService::startTask()
{
    if (task_handle_)
        return true;
    return xTaskCreatePinnedToCore(
               taskEntry,
               "audio_task",
               6144,
               this,
               2,
               &task_handle_,
               0) == pdPASS;
}

bool AudioService::suspendTask()
{
    stop();
    return handoff_.pause(task_handle_ != nullptr);
}

void AudioService::resumeTask()
{
    handoff_.resume();
}

void AudioService::deletePlayback()
{
    const es8311_handle_t codec = display_.codec();
    if (codec)
        es8311_voice_mute(codec, true);

    if (decoder_)
    {
        if (decoder_->isRunning())
            decoder_->stop();
        delete decoder_;
        decoder_ = nullptr;
    }
    if (file_)
    {
        delete file_;
        file_ = nullptr;
    }
    if (preloaded_data_)
    {
        free(preloaded_data_);
        preloaded_data_ = nullptr;
    }
}

void AudioService::stop()
{
    commands_.stop();
}

bool AudioService::play(const char *path, uint8_t volume, bool preload_to_memory)
{
    // Acceptance is immediate. Even a failed open publishes a completion
    // edge so boot screens never wait for the timeout on a missing file.
    return task_handle_ && !handoff_.requested() && display_.audioOutput() &&
           commands_.play(path, volume, preload_to_memory);
}

bool AudioService::startPlayback(const char *path, uint8_t volume, bool preload_to_memory)
{
    AudioOutputI2S *audio_output = display_.audioOutput();
    if (!audio_output) return false;
    const es8311_handle_t codec = display_.codec();
    if (codec)
    {
        es8311_voice_mute(codec, true);
        es8311_voice_volume_set(codec, 0, nullptr);
    }
    audio_output->SetGain(1.0f);
    display_.prepareAudioPlayback();

#ifndef MACLOCK_LOCAL
    if (const auto *sound = effects.find(path))
        file_ = new (std::nothrow) AudioFileSourcePROGMEM(sound->data, sound->size);
    if (!file_ && preload_to_memory)
    {
        fs::File source = LittleFS.open(path, "r");
        const size_t size = source ? source.size() : 0;
        if (size)
        {
            preloaded_data_ = static_cast<uint8_t *>(
                heap_caps_malloc(
                    size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
            if (preloaded_data_ &&
                source.read(preloaded_data_, size) == size)
            {
                file_ = new (std::nothrow) AudioFileSourcePROGMEM(
                    preloaded_data_, size);
            }
            else if (preloaded_data_)
            {
                free(preloaded_data_);
                preloaded_data_ = nullptr;
            }
        }
        source.close();
    }
#else
    (void)preload_to_memory;
#endif
    if (!file_)
        file_ = new (std::nothrow) AudioFileSourceLittleFS(path);
    decoder_ = new (std::nothrow) AudioGeneratorMP3();
    const bool started =
        file_ && decoder_ &&
        decoder_->begin(file_, audio_output);
    if (!started)
        deletePlayback();
    else if (codec)
    {
        // AudioOutputI2S::begin() preloads DMA with silence. Keep the
        // ES8311 muted while its clocks settle, then reveal that silent
        // stream before the decoder task starts sending MP3 samples.
        vTaskDelay(pdMS_TO_TICKS(5));
        es8311_voice_mute(codec, false);
        es8311_voice_volume_set(
            codec, audio_volume_codec_level(volume), nullptr);
    }

    return started;
}

void AudioService::setVolume(uint8_t volume)
{
    commands_.setVolume(volume);
}

bool AudioService::takeFinished()
{
    return commands_.takeFinished();
}

bool AudioService::running()
{
    return commands_.running();
}

void AudioService::taskEntry(void *context)
{
    static_cast<AudioService *>(context)->runTask();
}

void AudioService::runTask()
{
#ifndef MACLOCK_LOCAL
    effects.preload([](const char *path) { return LittleFS.open(path, "r"); },
                    [](size_t size) { return heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); });
#endif
    uint32_t generation = 0;
    for (;;)
    {
        if (handoff_.requested())
        {
            // Release LittleFS and I2S before advertising exclusive access.
            if (decoder_) deletePlayback();
            handoff_.acknowledge();
            vTaskDelay(1);
            continue;
        }
        runtime_metrics::sampleStack(runtime_metrics::Task::Audio);
        bool is_running = false;
        const auto command = commands_.take();
        if (command.replace)
        {
            generation = command.generation;
            if (decoder_) deletePlayback();
            if (command.play && !startPlayback(command.path, command.volume, command.preload))
                commands_.complete(generation);
        }
        else if (command.adjust && decoder_ && display_.codec())
        {
            es8311_voice_volume_set(display_.codec(), audio_volume_codec_level(command.volume), nullptr);
        }
        if (decoder_ && decoder_->isRunning())
        {
            is_running = true;
            const uint32_t start = micros();
            const bool more = decoder_->loop();
            runtime_metrics::observe(runtime_metrics::Metric::Audio, micros() - start);
            if (!more)
            {
                AudioOutputI2S *audio_output =
                    display_.audioOutput();
                if (audio_output)
                {
                    // The decoder has reached MP3 EOF, but DMA can still
                    // contain the last part of the sound. Queue silence
                    // until those samples have physically played before
                    // reporting completion or stopping I2S.
                    audio_output->flush();
                    // Allow the final DMA frame and the codec's analog
                    // output path to settle before muting. Without this
                    // short tail, the end of sounds such as the floppy
                    // loading sample can be clipped.
                    vTaskDelay(pdMS_TO_TICKS(75));
                }
                deletePlayback();
                is_running = false;
                commands_.complete(generation);
            }
        }
#ifdef MACLOCK_LOCAL
        // LocalAudioOutput blocks when its ring is full, so active desktop
        // decoding needs no timer wait. Even a nominal zero-duration Windows
        // wait can yield long enough to starve the WASAPI callback.
        if (!is_running)
            vTaskDelay(pdMS_TO_TICKS(10));
#else
        vTaskDelay(pdMS_TO_TICKS(is_running ? 1 : 10));
#endif
    }
}

void bind_audio_preview(AudioService &audio)
{
    g_preview_audio = &audio;
}

bool audio_preview_play(const char *path, uint8_t volume)
{
    return g_preview_audio &&
           g_preview_audio->play(path, volume);
}
