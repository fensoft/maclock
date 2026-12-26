#pragma once

#include <stddef.h>
#include <stdint.h>

#include <lvgl.h>

static constexpr size_t SOUND_SELECTOR_MAX_FILES = 64;
static constexpr size_t SOUND_SELECTOR_PATH_MAX = 96;

using SoundSelectorChangedCallback =
    void (*)(const char *path, void *user_data);
class SoundPreviewSink;

class SoundSelector
{
public:
    static void scan();
    // Stock files can be temporarily absent during an asset refresh.
    static bool isStockPath(const char *path);
    static const char *preferencePath(const char *path, const char *fallback_path);
    static const char *resolvePath(
        const char *path, const char *fallback_path);
    static const char *displayName(const char *path);
    static size_t count();
    static const char *pathAt(size_t index);
    // Same index as pathAt; null for an unreadable or malformed MP3.
    static const char *playablePathAt(size_t index);

    void begin(
        lv_obj_t *parent,
        const char *selected_path,
        uint8_t preview_volume,
        SoundPreviewSink &preview,
        SoundSelectorChangedCallback changed_callback,
        void *user_data);
    void setPath(const char *path);
    const char *path() const;
    void setPreviewVolume(uint8_t volume);
    void refreshLanguage();
    void reload(const char *selected_path);

    // LVGL callbacks use these fields through their instance user data.
    lv_obj_t *list = nullptr;
    lv_obj_t *play_button = nullptr;
    lv_obj_t *play_label = nullptr;
    lv_obj_t *volume_button = nullptr;
    lv_obj_t *volume_label = nullptr;
    lv_obj_t *empty_label = nullptr;
    lv_obj_t *items[SOUND_SELECTOR_MAX_FILES] = {};
    char preview_volume_text[5] = {};
    size_t selected = 0;
    uint8_t preview_volume = 0;
    SoundPreviewSink *preview = nullptr;
    SoundSelectorChangedCallback changed_callback = nullptr;
    void *user_data = nullptr;
};
