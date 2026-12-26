#pragma once

#include <Preferences.h>

#include "app_types.h"

class SettingsStore
{
public:
    bool begin();
    AppSettings load();

    Preferences &preferences();

    bool saveLanguage(UiLanguage value);
    bool saveDateFormat(UiDateFormat value);
    bool saveTemperatureUnit(UiTemperatureUnit value);
    bool saveCustomClockFace(const char *value);
    bool saveLoadingScreen(const char *value);
    bool saveFaceCustomization(
        const FaceCustomizationSettings &value);
    bool saveTimeFormat(const TimeFormatSettings &value);
    bool saveSaverScene(const SaverScene &scene);
    bool saveScreensaverMode(ScreensaverMode value);
    bool saveScreensaverDelay(uint8_t value);
    bool saveBootBrightness(BootBrightness value);
    bool saveBootMode(bool emulator);
    bool saveBrightness(uint8_t value);
    uint8_t loadBrightness() const;
    bool saveNightMode(const NightModeSettings &value);
    bool saveChime(const ChimeSettings &value, const char *sound_path);
    String loadChimePath(const char *fallback) const;
    String loadStartupSoundPath(const char *fallback) const;
    uint8_t loadStartupSoundVolume(uint8_t fallback) const;
    String loadFloppySoundPath(const char *fallback) const;
    uint8_t loadFloppySoundVolume(uint8_t fallback) const;
    bool saveSystemSounds(
        const char *startup_path, uint8_t startup_volume,
        const char *floppy_path, uint8_t floppy_volume);

private:
    Preferences preferences_;
};

Preferences &emulator_preferences();
