#pragma once

#include <stdint.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

// Single latest playback intent. No I/O, allocation or decoder work under mux.
class AudioMailbox
{
public:
    struct Command
    {
        uint32_t generation = 0;
        bool replace = false, play = false, preload = false, adjust = false;
        uint8_t volume = 0;
        char path[256] = {};
    };

    bool play(const char *path, uint8_t volume, bool preload)
    {
        if (!path) return false;
        const size_t length = strnlen(path, sizeof(pending_.path));
        if (!length || length == sizeof(pending_.path)) return false;
        portENTER_CRITICAL(&mux_);
        ++pending_.generation;
        pending_.replace = pending_.play = true;
        pending_.adjust = false;
        pending_.preload = preload;
        pending_.volume = volume;
        memcpy(pending_.path, path, length + 1);
        finished_ = false;
        portEXIT_CRITICAL(&mux_);
        return true;
    }

    void stop()
    {
        portENTER_CRITICAL(&mux_);
        ++pending_.generation;
        pending_.replace = true;
        pending_.play = pending_.adjust = finished_ = false;
        portEXIT_CRITICAL(&mux_);
    }

    void setVolume(uint8_t volume)
    {
        portENTER_CRITICAL(&mux_);
        pending_.volume = volume;
        pending_.adjust = pending_.play;
        portEXIT_CRITICAL(&mux_);
    }

    Command take()
    {
        Command result;
        portENTER_CRITICAL(&mux_);
        if (pending_.replace || pending_.adjust)
            result = pending_;
        pending_.replace = pending_.adjust = false;
        portEXIT_CRITICAL(&mux_);
        return result;
    }

    void complete(uint32_t generation)
    {
        portENTER_CRITICAL(&mux_);
        if (generation == pending_.generation && pending_.play)
        {
            pending_.play = pending_.adjust = false;
            finished_ = true;
        }
        portEXIT_CRITICAL(&mux_);
    }

    uint32_t generation()
    {
        portENTER_CRITICAL(&mux_);
        const auto id = pending_.generation;
        portEXIT_CRITICAL(&mux_);
        return id;
    }

    bool running()
    {
        portENTER_CRITICAL(&mux_);
        const bool active = pending_.play;
        portEXIT_CRITICAL(&mux_);
        return active;
    }

    bool takeFinished()
    {
        portENTER_CRITICAL(&mux_);
        const bool result = finished_;
        finished_ = false;
        portEXIT_CRITICAL(&mux_);
        return result;
    }

private:
    portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
    Command pending_;
    bool finished_ = false;
};
