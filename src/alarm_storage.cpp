#include "checked_preferences.h"
#include "alarm_ui_internal.h"

#include "audio_volume.h"

#include <stdio.h>

namespace
{
constexpr uint32_t kAlarmStorageMagic = 0x414C524D;
constexpr uint8_t kAlarmStorageVersion = 4;
constexpr uint8_t kAlarmStorageVersionV3 = 3;
constexpr uint8_t kAlarmStorageVersionV2 = 2;
constexpr uint8_t kAlarmStorageVersionV1 = 1;
constexpr uint8_t kAllWeekdays = 0x7F;
constexpr size_t kLegacyAlarmSoundCount = 3;

struct LegacyAlarmConfig
{
    uint8_t enabled;
    uint8_t hour;
    uint8_t minute;
    uint8_t weekdays;
    uint8_t sound;
    uint8_t volume;
};
static_assert(sizeof(LegacyAlarmConfig) == 6, "Legacy alarm storage layout changed");

template <size_t Count>
struct AlarmRecord
{
    uint32_t magic;
    uint8_t version;
    AlarmSettings alarms[Count];
};
using AlarmStorage = AlarmRecord<kAlarmCount>;
using AlarmStorageV3 = AlarmRecord<kLegacyAlarmCount>;
static_assert(sizeof(AlarmStorageV3) == 108, "V3 alarm storage layout changed");

struct LegacyAlarmStorage
{
    uint32_t magic;
    uint8_t version;
    LegacyAlarmConfig alarms[kLegacyAlarmCount];
};
static_assert(sizeof(LegacyAlarmStorage) == 24, "Legacy alarm storage layout changed");

const char *const kLegacySoundPaths[kLegacyAlarmSoundCount] = {
    "/quack.mp3", "/startup.mp3", "/floppy.mp3"};

bool legacy_alarm_config_is_valid(const LegacyAlarmConfig &alarm, bool version_one)
{
    return alarm.enabled <= 1 && alarm.hour < 24 && alarm.minute < 60 &&
           (alarm.weekdays & ~kAllWeekdays) == 0 && alarm.sound < kLegacyAlarmSoundCount &&
           alarm.volume < (version_one ? 4 : kAudioVolumeLevelCount);
}

void migrate_legacy_alarm(AlarmSettings &target, const LegacyAlarmConfig &source, bool version_one)
{
    target = AlarmSettings();
    target.enabled = source.enabled;
    target.hour = source.hour;
    target.minute = source.minute;
    target.weekdays = source.weekdays;
    target.sound = source.sound;
    target.volume = version_one ? audio_volume_legacy_index(source.volume) : source.volume;
}

void set_defaults(AlarmService &owner)
{
    auto &model = owner.state();
    memset(model.alarms, 0, sizeof(model.alarms));
    for (size_t i = 0; i < kAlarmCount; ++i)
    {
        model.alarms[i].hour = static_cast<uint8_t>(7 + i);
        model.alarms[i].weekdays = kAllWeekdays;
        model.alarms[i].sound = 0;
        model.alarms[i].volume = kDefaultAudioVolumeIndex;
        strlcpy(model.alarm_sound_paths[i], "/quack.mp3", SOUND_SELECTOR_PATH_MAX);
        model.last_trigger_minute[i] = UINT32_MAX;
    }
}

void load_sound_paths(AlarmService &owner, Preferences &preferences, size_t count)
{
    auto &model = owner.state();
    for (size_t i = 0; i < count; ++i)
    {
        char key[20];
        snprintf(key, sizeof(key), "alarm_sound_%u", static_cast<unsigned>(i));
        const uint8_t legacy_sound = model.alarms[i].sound < kLegacyAlarmSoundCount ? model.alarms[i].sound : 0;
        const String saved = preferences.getString(key, kLegacySoundPaths[legacy_sound]);
        strlcpy(model.alarm_sound_paths[i], saved.c_str(), SOUND_SELECTOR_PATH_MAX);
    }
}
}

bool alarm_config_is_valid(const AlarmSettings &alarm)
{
    return alarm.enabled <= 1 && alarm.hour < 24 && alarm.minute < 60 &&
           (alarm.weekdays & ~kAllWeekdays) == 0 && alarm.sound < kLegacyAlarmSoundCount &&
           alarm.volume < kAudioVolumeLevelCount && alarm.one_time <= 1 &&
           alarm.gradual_volume <= 1 && alarm.sunrise <= 1 &&
           memchr(alarm.label, '\0', sizeof(alarm.label)) != nullptr;
}

bool alarm_storage_save(AlarmService &owner)
{
    auto &model = owner.state();
    if (!model.preferences)
        return false;
    AlarmStorage storage = {};
    storage.magic = kAlarmStorageMagic;
    storage.version = kAlarmStorageVersion;
    memcpy(storage.alarms, model.alarms, sizeof(model.alarms));
    AlarmStorage saved = {};
    const bool unchanged =
        model.preferences->getBytesLength("alarms_v1") == sizeof(saved) &&
        model.preferences->getBytes("alarms_v1", &saved, sizeof(saved)) == sizeof(saved) &&
        !memcmp(&saved, &storage, sizeof(saved));
    if (!unchanged &&
        model.preferences->putBytes("alarms_v1", &storage, sizeof(storage)) != sizeof(storage))
        return false;
    for (size_t i = 0; i < kAlarmCount; ++i)
    {
        char key[20];
        snprintf(key, sizeof(key), "alarm_sound_%u", static_cast<unsigned>(i));
        if (ChangedPreferences(*model.preferences).putString(key, model.alarm_sound_paths[i]) != strlen(model.alarm_sound_paths[i]))
            return false;
    }
    return true;
}

void alarm_storage_begin(AlarmService &service, Preferences &preferences)
{
    auto &model = service.state();
    model.preferences = &preferences;
    set_defaults(service);
    service.clearPending();
    bool storage_valid = false;
    bool migrated = false;
    const size_t storage_length = preferences.getBytesLength("alarms_v1");
    if (storage_length == sizeof(AlarmStorage) || storage_length == sizeof(AlarmStorageV3))
    {
        // The v3 prefix has the same layout, including its original three
        // settings. Never copy its trailing padding into the fourth slot.
        const bool v3 = storage_length == sizeof(AlarmStorageV3);
        const size_t count = v3 ? kLegacyAlarmCount : kAlarmCount;
        AlarmStorage storage = {};
        storage_valid = preferences.getBytes("alarms_v1", &storage, storage_length) == storage_length &&
                        storage.magic == kAlarmStorageMagic &&
                        storage.version == (v3 ? kAlarmStorageVersionV3 : kAlarmStorageVersion);
        for (size_t i = 0; storage_valid && i < count; ++i)
            storage_valid = alarm_config_is_valid(storage.alarms[i]);
        if (storage_valid)
        {
            memcpy(model.alarms, storage.alarms, count * sizeof(AlarmSettings));
            migrated = v3;
        }
    }
    else if (storage_length == sizeof(LegacyAlarmStorage))
    {
        LegacyAlarmStorage storage = {};
        storage_valid = preferences.getBytes("alarms_v1", &storage, sizeof(storage)) == sizeof(storage) &&
                        storage.magic == kAlarmStorageMagic &&
                        (storage.version == kAlarmStorageVersionV1 || storage.version == kAlarmStorageVersionV2);
        const bool version_one = storage.version == kAlarmStorageVersionV1;
        for (size_t i = 0; storage_valid && i < kLegacyAlarmCount; ++i)
            storage_valid = legacy_alarm_config_is_valid(storage.alarms[i], version_one);
        if (storage_valid)
        {
            for (size_t i = 0; i < kLegacyAlarmCount; ++i)
                migrate_legacy_alarm(model.alarms[i], storage.alarms[i], version_one);
            migrated = true;
        }
    }
    // begin() runs before OTA verification. Decode old slots in RAM only:
    // rollback firmware must still be able to read its original record.
    // The next actual alarm save writes the new format.
    load_sound_paths(service, preferences, migrated ? kLegacyAlarmCount : kAlarmCount);
}
