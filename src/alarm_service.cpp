#include "alarm_ui_internal.h"

#include "audio_volume.h"
#include "sound_selector.h"

namespace
{
constexpr uint32_t kAlarmRampStepMs = 10000;
}

AlarmService *active_alarm_service = nullptr;

AlarmService::State &AlarmService::state()
{
    return *state_;
}

void AlarmService::begin(Preferences &preferences)
{
    if (!state_)
        state_ = new State();
    active_alarm_service = this;
    alarm_storage_begin(*this, preferences);
}

void AlarmService::poll(const DateTime &now, uint32_t tick)
{
    const uint32_t now_seconds = now.unixtime();
    const AlarmMinute current(now, now_seconds);
    state_->observed_minute = current.stamp;
    // Detect only the current wall-clock minute, never replay a clock jump.
    // Each slot can have one outstanding delivery, even in a blocked view.
    for (size_t i = 0; i < kAlarmCount; ++i)
    {
        if (state_->snoozed[i] &&
            static_cast<int32_t>(tick - state_->snooze_deadline_ms[i]) >= 0)
        {
            if (!state_->pending_at[i])
                state_->pending_at[i] = now_seconds;
            state_->snoozed[i] = 0;
        }
        if (!current.matches(state_->alarms[i], state_->last_trigger_minute[i]))
            continue;
        state_->last_trigger_minute[i] = current.stamp;
        if (!state_->pending_at[i])
            state_->pending_at[i] = current.stamp * 60;
    }
}

int AlarmService::takeDue()
{
    // Oldest first; equal times retain slot order. Committing only the
    // presented ID keeps a queued one-time alarm armed across a reboot.
    size_t index = kAlarmCount;
    for (size_t i = 0; i < kAlarmCount; ++i)
        if (state_->pending_at[i] &&
            (index == kAlarmCount || state_->pending_at[i] < state_->pending_at[index]))
            index = i;
    if (index == kAlarmCount)
        return -1;
    state_->overdue = state_->pending_at[index] / 60 < state_->observed_minute;
    state_->pending_at[index] = 0;
    AlarmSettings &alarm = state_->alarms[index];
    if (alarm.enabled && alarm.one_time)
    {
        alarm.enabled = 0;
        // A suspended editor must not re-enable a delivered alarm on Save.
        AlarmSettings &draft = state_->edit_alarms[index];
        if (draft.one_time && draft.hour == alarm.hour && draft.minute == alarm.minute)
            draft.enabled = 0;
        alarm_storage_save();
    }
    return static_cast<int>(index);
}

void AlarmService::snooze(size_t alarm_index, uint32_t tick)
{
    if (alarm_index >= kAlarmCount)
        return;
    state_->snoozed[alarm_index] = true;
    state_->snooze_deadline_ms[alarm_index] = tick + kAlarmSnoozeSeconds * 1000;
}

void AlarmService::clearPending()
{
    memset(state_->snoozed, 0, sizeof(state_->snoozed));
    memset(state_->pending_at, 0, sizeof(state_->pending_at));
}

bool AlarmService::hasActiveIndicator() const
{
    for (size_t i = 0; i < kAlarmCount; ++i)
        if (state_->alarms[i].enabled || state_->snoozed[i] || state_->pending_at[i])
            return true;
    return false;
}

bool AlarmService::upcoming(const DateTime &now, UpcomingAlarm &upcoming_alarm, uint32_t tick) const
{
    upcoming_alarm = UpcomingAlarm();
    const uint32_t now_seconds = now.unixtime();
    uint32_t best_time = UINT32_MAX;
    int best_index = -1;
    bool best_snoozed = false;
    for (size_t i = 0; i < kAlarmCount; ++i)
    {
        const int32_t remaining = static_cast<int32_t>(state_->snooze_deadline_ms[i] - tick);
        const uint32_t projected = now_seconds + (static_cast<uint32_t>(remaining) + 999) / 1000;
        if (state_->snoozed[i] && remaining > 0 && projected < best_time)
        {
            best_time = projected;
            best_index = static_cast<int>(i);
            best_snoozed = true;
        }
        const AlarmSettings &alarm = state_->alarms[i];
        if (!alarm.enabled)
            continue;
        for (uint8_t day_offset = 0; day_offset <= 7; ++day_offset)
        {
            const DateTime day(now_seconds + static_cast<uint32_t>(day_offset) * 86400U);
            const DateTime candidate(day.year(), day.month(), day.day(), alarm.hour, alarm.minute, 0);
            const uint32_t candidate_time = candidate.unixtime();
            if (candidate_time <= now_seconds ||
                !AlarmMinute(candidate, candidate_time).matches(alarm, state_->last_trigger_minute[i]))
                continue;
            if (candidate_time < best_time)
            {
                best_time = candidate_time;
                best_index = static_cast<int>(i);
                best_snoozed = false;
            }
            break;
        }
    }
    if (best_index < 0)
        return false;
    const AlarmSettings &alarm = state_->alarms[static_cast<size_t>(best_index)];
    const DateTime next(best_time);
    upcoming_alarm.valid = true;
    upcoming_alarm.snoozed = best_snoozed;
    upcoming_alarm.one_time = !best_snoozed && alarm.one_time;
    upcoming_alarm.index = static_cast<size_t>(best_index);
    upcoming_alarm.unix_time = best_time;
    const DateTime today(now.year(), now.month(), now.day(), 0, 0, 0);
    const DateTime next_day(next.year(), next.month(), next.day(), 0, 0, 0);
    upcoming_alarm.day_offset = static_cast<uint8_t>((next_day.unixtime() - today.unixtime()) / 86400);
    upcoming_alarm.weekday = static_cast<uint8_t>((next.dayOfTheWeek() + 6) % 7);
    upcoming_alarm.hour = next.hour();
    upcoming_alarm.minute = next.minute();
    strlcpy(upcoming_alarm.label, alarm.label, sizeof(upcoming_alarm.label));
    return true;
}

const char *AlarmService::soundPreference(size_t alarm_index) const
{
    return alarm_index < kAlarmCount ? state_->alarm_sound_paths[alarm_index] : "/quack.mp3";
}

const char *AlarmService::soundPath(size_t alarm_index) const
{
    return SoundSelector::resolvePath(soundPreference(alarm_index), "/quack.mp3");
}

uint8_t AlarmService::volume(size_t alarm_index) const
{
    return audio_volume_from_index(alarm_index < kAlarmCount ? state_->alarms[alarm_index].volume : kDefaultAudioVolumeIndex);
}

uint8_t AlarmService::ringingVolume(size_t alarm_index, uint32_t elapsed_ms) const
{
    if (alarm_index >= kAlarmCount || !state_->alarms[alarm_index].gradual_volume)
        return volume(alarm_index);
    size_t step = elapsed_ms / kAlarmRampStepMs;
    if (step > state_->alarms[alarm_index].volume)
        step = state_->alarms[alarm_index].volume;
    return audio_volume_from_index(static_cast<uint8_t>(step));
}

AlarmSettings AlarmService::settings(size_t alarm_index) const
{
    return alarm_index < kAlarmCount ? state_->alarms[alarm_index] : AlarmSettings();
}

bool AlarmService::configure(size_t alarm_index, const AlarmSettings &settings, const char *sound_path)
{
    if (alarm_index >= kAlarmCount || !alarm_config_is_valid(settings) || !sound_path || !sound_path[0])
        return false;
    updateSchedule(alarm_index, settings);
    strlcpy(state_->alarm_sound_paths[alarm_index], SoundSelector::preferencePath(sound_path, "/quack.mp3"), SOUND_SELECTOR_PATH_MAX);
    return alarm_storage_save();
}

void AlarmService::updateSchedule(size_t index, const AlarmSettings &settings)
{
    if (index >= kAlarmCount)
        return;
    AlarmSettings &old = state_->alarms[index];
    if (old.enabled != settings.enabled || old.hour != settings.hour ||
        old.minute != settings.minute || old.one_time != settings.one_time ||
        old.weekdays != settings.weekdays)
    {
        state_->pending_at[index] = 0;
        state_->snoozed[index] = 0;
    }
    // Cosmetic edits must not re-arm an occurrence in the same minute.
    old = settings;
}
