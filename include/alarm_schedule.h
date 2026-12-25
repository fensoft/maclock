#pragma once

#include <RTClib.h>
#include "audio_volume.h"

static constexpr size_t kAlarmLabelMaxLength = 24;

struct AlarmSettings
{
    uint8_t enabled = 0;
    uint8_t hour = 7;
    uint8_t minute = 0;
    uint8_t weekdays = 0x7F;
    uint8_t sound = 0;
    uint8_t volume = kDefaultAudioVolumeIndex;
    uint8_t one_time = 0;
    uint8_t gradual_volume = 0;
    uint8_t sunrise = 0;
    char label[kAlarmLabelMaxLength + 1] = "";
};

// The RTC exposes local civil time. A repeated minute after a backward
// correction represents the same occurrence, not a second delivery.
// Compute the weekday once per poll, not once per configured alarm.
struct AlarmMinute
{
    AlarmMinute(const DateTime &date, uint32_t seconds)
        : stamp(seconds / 60), hour(date.hour()), minute(date.minute()),
          weekday_bit(1U << ((date.dayOfTheWeek() + 6) % 7)) {}

    bool matches(const AlarmSettings &alarm, uint32_t last_trigger) const
    {
        return alarm.enabled && alarm.hour == hour && alarm.minute == minute &&
               (alarm.one_time || (alarm.weekdays & weekday_bit)) &&
               last_trigger != stamp;
    }

    uint32_t stamp;
    uint8_t hour, minute, weekday_bit;
};
