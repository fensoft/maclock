#pragma once

#include <stddef.h>
#include <stdint.h>

#include <Preferences.h>
#include <lvgl.h>

#include "app_event_sink.h"
#include "sound_selector.h"

static constexpr size_t kTimerCount = 3;
static constexpr size_t kTimerLabelMaxLength = 24;

class TimerService
{
public:
    struct State;

    void begin(Preferences &preferences);
    void update(uint32_t now_ms);
    bool takeFinished();
    size_t finishedIndex() const;
    const char *finishedSound() const;
    uint8_t finishedVolume() const;
    bool active(size_t index = 0) const;
    bool paused(size_t index) const;
    void togglePause(size_t index, uint32_t now_ms);
    uint32_t remainingSeconds(uint32_t now_ms, size_t index = 0) const;
    uint32_t soonestRemaining(uint32_t now_ms) const;
    void formatRemaining(
        uint32_t now_ms, char *text, size_t text_size) const;
    void start(uint16_t minutes, size_t index = 0, uint32_t now_ms = millis());
    void cancel(size_t index = 0);
    bool configure(
        uint16_t minutes, const char *sound_path, uint8_t volume,
        size_t index = 0, const char *label = nullptr);
    uint16_t selectedMinutes(size_t index = 0) const;
    const char *label(size_t index) const;
    const char *soundPreference(size_t index = 0) const;
    const char *soundPath(size_t index = 0) const;
    uint8_t volume(size_t index = 0) const;
    uint8_t volumeIndex(size_t index = 0) const;

    State &state();

private:
    State *state_ = nullptr;
};

class TimerView
{
public:
    explicit TimerView(TimerService &service)
        : service_(service) {}

    void begin(lv_obj_t *screen, AppEventSink &events);
    void hide();
    void enter(uint32_t now_ms, bool resume = false);
    void show(uint32_t now_ms);
    void showFinished();
    void refreshLanguage();

private:
    TimerService &service_;
};
