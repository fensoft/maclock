#include "saver_scene_json.h"
#include "checked_preferences.h"
#include "settings_store.h"

#include "audio_volume.h"
#include "brightness.h"

#include <string.h>

namespace
{
SettingsStore *g_settings_store = nullptr;
constexpr char kContinuousSecondsKey[] = "cont_seconds";
static_assert(sizeof(kContinuousSecondsKey) <= 16, "NVS key too long");

template <typename Enum>
Enum load_enum(Preferences &preferences,
               const char *key,
               Enum fallback,
               Enum count)
{
    const uint8_t saved =
        preferences.getUChar(key, static_cast<uint8_t>(fallback));
    return saved < static_cast<uint8_t>(count)
               ? static_cast<Enum>(saved)
               : fallback;
}
}

bool SettingsStore::begin()
{
    g_settings_store = this;
    if (!preferences_.begin("maclock", false))
        return false;

    static constexpr uint8_t kCurrentVolumeScale = 2;
    const uint8_t saved_scale =
        preferences_.getUChar("volume_scale", 1);
    if (saved_scale < kCurrentVolumeScale)
    {
        if (preferences_.isKey("chime_volume"))
        {
            ChangedPreferences(preferences_).putUChar(
                "chime_volume",
                audio_volume_legacy_index(
                    preferences_.getUChar("chime_volume", 1)));
        }
        if (preferences_.isKey("timer_volume"))
        {
            ChangedPreferences(preferences_).putUChar(
                "timer_volume",
                audio_volume_legacy_index(
                    preferences_.getUChar("timer_volume", 2)));
        }
        if (preferences_.isKey("startup_volume"))
        {
            ChangedPreferences(preferences_).putUChar(
                "startup_volume",
                audio_volume_nearest_level(
                    preferences_.getUChar("startup_volume", 80)));
        }
        if (preferences_.isKey("floppy_volume"))
        {
            ChangedPreferences(preferences_).putUChar(
                "floppy_volume",
                audio_volume_nearest_level(
                    preferences_.getUChar("floppy_volume", 60)));
        }
        ChangedPreferences(preferences_).putUChar(
            "volume_scale", kCurrentVolumeScale);
    }
    return true;
}

AppSettings SettingsStore::load()
{
    AppSettings settings;
    const uint8_t saved_language = preferences_.getUChar(
        "language", UI_LANGUAGE_ENGLISH);
    settings.language =
        saved_language < UI_LANGUAGE_COUNT
            ? static_cast<UiLanguage>(saved_language)
            : UI_LANGUAGE_ENGLISH;
    const uint8_t saved_date_format = preferences_.getUChar(
        "date_format", UI_DATE_FORMAT_DMY);
    settings.date_format =
        saved_date_format < UI_DATE_FORMAT_COUNT
            ? static_cast<UiDateFormat>(saved_date_format)
            : UI_DATE_FORMAT_DMY;
    const uint8_t saved_temperature_unit = preferences_.getUChar(
        "temp_unit", UI_TEMPERATURE_CELSIUS);
    settings.temperature_unit =
        saved_temperature_unit < UI_TEMPERATURE_UNIT_COUNT
            ? static_cast<UiTemperatureUnit>(saved_temperature_unit)
            : UI_TEMPERATURE_CELSIUS;
    strlcpy(
        settings.custom_clock_face,
        preferences_.getString("custom_face", "").c_str(),
        sizeof(settings.custom_clock_face));
    if (!settings.custom_clock_face[0])
        strlcpy(settings.custom_clock_face, "macintosh",
            sizeof(settings.custom_clock_face));
    strlcpy(
        settings.loading_screen,
        preferences_.getString("loading_screen", "").c_str(),
        sizeof(settings.loading_screen));
    settings.face_customization.flip_speed = load_enum(
        preferences_, "animation_speed",
        FlipAnimationSpeed::Normal,
        FlipAnimationSpeed::Count);
    settings.face_customization.colon_blink = load_enum(
        preferences_, "colon_blink", ColonBlinkInterval::OneSecond,
        ColonBlinkInterval::Count);
    settings.face_customization.continuous_seconds =
        preferences_.getBool(kContinuousSecondsKey, false);
    settings.time_format.hour_format = load_enum(
        preferences_, "hour_format",
        HourFormat::Hour24, HourFormat::Count);
    settings.time_format.show_seconds =
        preferences_.getBool("show_seconds", false);
    const String scene = preferences_.getString("saver_scene", "");
    if (scene.length())
        saver_scene::parse(scene.c_str(), settings.saver_scene);
    settings.screensaver_mode = load_enum(
        preferences_, "screen_mode",
        ScreensaverMode::Off, ScreensaverMode::Count);
    settings.screensaver_delay_index =
        preferences_.getUChar("screen_delay", 1);
    if (settings.screensaver_delay_index >=
        kScreensaverDelayCount)
        settings.screensaver_delay_index = 1;
    settings.boot_brightness = load_enum(
        preferences_, "boot_brightness",
        BootBrightness::Latest,
        static_cast<BootBrightness>(3));
    settings.boot_floppy_emulator =
        preferences_.getBool("floppy_emulator", false);

    settings.night_mode.enabled =
        preferences_.getBool("night_enabled", false);
    settings.night_mode.start_hour =
        preferences_.getUChar("night_start", 22);
    settings.night_mode.end_hour =
        preferences_.getUChar("night_end", 7);
    settings.night_mode.screen_off_enabled =
        preferences_.getBool("night_off", false);
    settings.night_mode.screen_off_hour =
        preferences_.getUChar("night_off_at", 23);
    if (settings.night_mode.start_hour >= 24)
        settings.night_mode.start_hour = 22;
    if (settings.night_mode.end_hour >= 24)
        settings.night_mode.end_hour = 7;
    if (settings.night_mode.screen_off_hour >= 24)
        settings.night_mode.screen_off_hour = 23;

    settings.chime.mode = load_enum(
        preferences_, "chime_mode",
        ChimeMode::Off, ChimeMode::Count);
    settings.chime.sound = preferences_.getUChar("chime_sound", 0);
    settings.chime.volume = preferences_.getUChar("chime_volume", 2);
    settings.chime.quiet_enabled =
        preferences_.getBool("chime_quiet", true);
    settings.chime.quiet_start_hour =
        preferences_.getUChar("quiet_start", 22);
    settings.chime.quiet_end_hour =
        preferences_.getUChar("quiet_end", 7);
    if (settings.chime.sound >= 3)
        settings.chime.sound = 0;
    if (settings.chime.volume >= kAudioVolumeLevelCount)
        settings.chime.volume = 2;
    if (settings.chime.quiet_start_hour >= 24)
        settings.chime.quiet_start_hour = 22;
    if (settings.chime.quiet_end_hour >= 24)
        settings.chime.quiet_end_hour = 7;
    return settings;
}

Preferences &SettingsStore::preferences()
{
    return preferences_;
}

bool SettingsStore::saveLanguage(UiLanguage value)
{
    return ChangedPreferences(preferences_).putUChar("language", static_cast<uint8_t>(value)) == 1;
}

bool SettingsStore::saveDateFormat(UiDateFormat value)
{
    return ChangedPreferences(preferences_).putUChar("date_format", static_cast<uint8_t>(value)) == 1;
}

bool SettingsStore::saveTemperatureUnit(UiTemperatureUnit value)
{
    return ChangedPreferences(preferences_).putUChar("temp_unit", static_cast<uint8_t>(value)) == 1;
}

bool SettingsStore::saveCustomClockFace(const char *value)
{
    return savePreferenceText(preferences_, "custom_face", value);
}

bool SettingsStore::saveLoadingScreen(const char *value)
{
    return savePreferenceText(preferences_, "loading_screen", value);
}

bool SettingsStore::saveFaceCustomization(
    const FaceCustomizationSettings &value)
{
    return ChangedPreferences(preferences_).putBool(
               kContinuousSecondsKey, value.continuous_seconds) == 1 &&
           ChangedPreferences(preferences_).putUChar(
               "animation_speed", static_cast<uint8_t>(value.flip_speed)) == 1 &&
           ChangedPreferences(preferences_).putUChar(
               "colon_blink", static_cast<uint8_t>(value.colon_blink)) == 1;
}

bool SettingsStore::saveTimeFormat(
    const TimeFormatSettings &value)
{
    return ChangedPreferences(preferences_).putUChar(
               "hour_format", static_cast<uint8_t>(value.hour_format)) == 1 &&
           ChangedPreferences(preferences_).putBool("show_seconds", value.show_seconds) == 1;
}

bool SettingsStore::saveSaverScene(const SaverScene &scene)
{
    JsonDocument document;
    saver_scene::write(document.to<JsonObject>(), scene);
    String json;
    if (document.overflowed())
        return false;
    serializeJson(document, json);
    return json.length() == measureJson(document) &&
        savePreferenceText(preferences_, "saver_scene", json.c_str());
}

bool SettingsStore::saveScreensaverMode(ScreensaverMode value)
{
    return ChangedPreferences(preferences_).putUChar("screen_mode", static_cast<uint8_t>(value)) == 1;
}

bool SettingsStore::saveScreensaverDelay(uint8_t value)
{
    return ChangedPreferences(preferences_).putUChar("screen_delay", value) == 1;
}

bool SettingsStore::saveBootBrightness(BootBrightness value)
{
    return ChangedPreferences(preferences_).putUChar("boot_brightness", static_cast<uint8_t>(value)) == 1;
}

bool SettingsStore::saveBootMode(bool emulator)
{
    return ChangedPreferences(preferences_).putBool("floppy_emulator", emulator) == 1;
}

bool SettingsStore::saveBrightness(uint8_t value)
{
    return ChangedPreferences(preferences_).putUChar("brightness", value) == 1;
}

uint8_t SettingsStore::loadBrightness() const
{
    uint8_t brightness =
        const_cast<Preferences &>(preferences_)
            .getUChar("brightness", 6);
    return brightness <= kBrightnessMax ? brightness : 6;
}

bool SettingsStore::saveNightMode(const NightModeSettings &value)
{
    return ChangedPreferences(preferences_).putBool("night_enabled", value.enabled) == 1 &&
           ChangedPreferences(preferences_).putUChar("night_start", value.start_hour) == 1 &&
           ChangedPreferences(preferences_).putUChar("night_end", value.end_hour) == 1 &&
           ChangedPreferences(preferences_).putBool("night_off", value.screen_off_enabled) == 1 &&
           ChangedPreferences(preferences_).putUChar("night_off_at", value.screen_off_hour) == 1;
}

bool SettingsStore::saveChime(const ChimeSettings &value,
                              const char *sound_path)
{
    return ChangedPreferences(preferences_).putUChar("chime_mode", static_cast<uint8_t>(value.mode)) == 1 &&
           ChangedPreferences(preferences_).putUChar("chime_sound", value.sound) == 1 &&
           ChangedPreferences(preferences_).putUChar("chime_volume", value.volume) == 1 &&
           ChangedPreferences(preferences_).putBool("chime_quiet", value.quiet_enabled) == 1 &&
           ChangedPreferences(preferences_).putUChar("quiet_start", value.quiet_start_hour) == 1 &&
           ChangedPreferences(preferences_).putUChar("quiet_end", value.quiet_end_hour) == 1 &&
           (!sound_path || savePreferenceText(preferences_, "chime_path", sound_path));
}

String SettingsStore::loadChimePath(const char *fallback) const
{
    return const_cast<Preferences &>(preferences_)
        .getString("chime_path", fallback);
}

String SettingsStore::loadStartupSoundPath(
    const char *fallback) const
{
    return const_cast<Preferences &>(preferences_)
        .getString("startup_sound", fallback);
}

uint8_t SettingsStore::loadStartupSoundVolume(
    uint8_t fallback) const
{
    const uint8_t value =
        const_cast<Preferences &>(preferences_)
            .getUChar("startup_volume", fallback);
    return audio_volume_nearest_level(
        value <= 100 ? value : fallback);
}

String SettingsStore::loadFloppySoundPath(
    const char *fallback) const
{
    return const_cast<Preferences &>(preferences_)
        .getString("floppy_sound", fallback);
}

uint8_t SettingsStore::loadFloppySoundVolume(
    uint8_t fallback) const
{
    const uint8_t value =
        const_cast<Preferences &>(preferences_)
            .getUChar("floppy_volume", fallback);
    return audio_volume_nearest_level(
        value <= 100 ? value : fallback);
}

bool SettingsStore::saveSystemSounds(
    const char *startup_path, uint8_t startup_volume,
    const char *floppy_path, uint8_t floppy_volume)
{
    return (!startup_path || savePreferenceText(preferences_, "startup_sound", startup_path)) &&
           ChangedPreferences(preferences_).putUChar("startup_volume", startup_volume) == 1 &&
           (!floppy_path || savePreferenceText(preferences_, "floppy_sound", floppy_path)) &&
           ChangedPreferences(preferences_).putUChar("floppy_volume", floppy_volume) == 1;
}

Preferences &emulator_preferences()
{
    return g_settings_store->preferences();
}
