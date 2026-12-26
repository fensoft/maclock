#pragma once

#include <stddef.h>
#include <stdint.h>

#include <Preferences.h>
#include <RTClib.h>
#include <lvgl.h>

#include "alarm_schedule.h"
#include "app_event_sink.h"

static constexpr size_t kLegacyAlarmCount = 3;
static constexpr size_t kAlarmCount = 8;
static constexpr uint32_t kAlarmSnoozeSeconds = 9 * 60;

struct UpcomingAlarm
{
    bool valid = false;
    bool snoozed = false;
    bool one_time = false;
    size_t index = 0;
    uint32_t unix_time = 0;
    uint8_t day_offset = 0;
    uint8_t weekday = 0;
    uint8_t hour = 0;
    uint8_t minute = 0;
    char label[kAlarmLabelMaxLength + 1] = "";
};

class AlarmService
{
public:
    struct State;

    void begin(Preferences &preferences);
    void poll(const DateTime &now, uint32_t tick = millis());
    int takeDue();
    void snooze(size_t alarm_index, uint32_t tick);
    void clearPending();
    void updateSchedule(size_t alarm_index, const AlarmSettings &settings);
    bool hasActiveIndicator() const;
    bool upcoming(
        const DateTime &now, UpcomingAlarm &upcoming_alarm,
        uint32_t tick = millis()) const;
    const char *soundPreference(size_t alarm_index) const;
    const char *soundPath(size_t alarm_index) const;
    uint8_t volume(size_t alarm_index) const;
    uint8_t ringingVolume(
        size_t alarm_index, uint32_t elapsed_ms) const;
    AlarmSettings settings(size_t alarm_index) const;
    bool configure(
        size_t alarm_index,
        const AlarmSettings &settings,
        const char *sound_path);

    State &state();

private:
    State *state_ = nullptr;
};

class AlarmView
{
    AlarmService &service_;

public:
    explicit AlarmView(AlarmService &service) : service_(service) {}
    void begin(lv_obj_t *screen, AppEventSink &events);
    void hide();
    void enter(const DateTime &now, bool resume = false);
    void showEditor();
    void showRinging(size_t alarm_index);
    void updateRinging(
        size_t alarm_index, uint32_t elapsed_ms);
    void refreshLanguage();
};
