#include "sound_selector.h"
#include "app_event_sink.h"
#include "audio_volume.h"
#include "localization.h"
#include "selector_list_style.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>

LV_FONT_DECLARE(lv_font_chicago_8);

namespace
{
static char g_paths[SOUND_SELECTOR_MAX_FILES]
                   [SOUND_SELECTOR_PATH_MAX] = {};
static bool g_jukebox[SOUND_SELECTOR_MAX_FILES] = {};
static size_t g_path_count = 0;
static bool g_scanned = false;
static constexpr lv_coord_t kSelectorHeight = 124;
static constexpr lv_coord_t kListWidth = 184;
static constexpr lv_coord_t kPlayWidth = 68;
static constexpr lv_coord_t kControlHeight = 58;
static constexpr lv_coord_t kHorizontalInset = 8;

static bool is_mp3_path(const char *path)
{
    if (!path)
        return false;
    const size_t length = strlen(path);
    return length >= 4 &&
           strcasecmp(path + length - 4, ".mp3") == 0;
}

// Probe once during the existing library scan, not on every navigation tick.
// Check the first Layer III frame after any ID3v2 tag; decoding stays in audio.
static bool has_mp3_frame(fs::File &file)
{
    uint8_t header[10];
    if (file.read(header, sizeof(header)) != sizeof(header)) return false;
    uint32_t offset = 0;
    if (!memcmp(header, "ID3", 3))
    {
        for (unsigned i = 6; i < 10; ++i)
        {
            if (header[i] & 0x80) return false;
            offset = (offset << 7) | header[i];
        }
        offset += 10;
        if (header[3] == 4 && (header[5] & 0x10)) offset += 10; // v2.4 footer
        if (offset >= file.size() || !file.seek(offset) || file.read(header, 4) != 4)
            return false;
    }
    return file.size() - offset >= 24 && header[0] == 0xff &&
           (header[1] & 0xe6) == 0xe2 && (header[1] & 0x18) != 0x08 &&
           (header[2] & 0xf0) != 0xf0 && (header[2] & 0x0c) != 0x0c;
}

static void add_path(fs::File &entry)
{
    const char *path = entry.path();
    if (!path || !path[0] ||
        g_path_count >= SOUND_SELECTOR_MAX_FILES)
    {
        return;
    }

    char normalized[SOUND_SELECTOR_PATH_MAX];
    const int length = snprintf(normalized, sizeof(normalized), "%s%s", path[0] == '/' ? "" : "/", path);
    if (length < 0 || size_t(length) >= sizeof(normalized)) return;

    for (size_t i = 0; i < g_path_count; ++i)
    {
        if (strcasecmp(g_paths[i], normalized) == 0)
            return;
    }
    static constexpr char prefix[] = "/jukebox/";
    g_jukebox[g_path_count] = !strncmp(normalized, prefix, sizeof(prefix) - 1) &&
                              has_mp3_frame(entry);
    strlcpy(
        g_paths[g_path_count++], normalized,
        SOUND_SELECTOR_PATH_MAX);
}

static void scan_directory(fs::File &directory)
{
    fs::File entry = directory.openNextFile();
    while (entry)
    {
        if (entry.isDirectory())
        {
            scan_directory(entry);
        }
        else if (is_mp3_path(entry.path()))
        {
            add_path(entry);
        }
        entry.close();
        entry = directory.openNextFile();
    }
}

static void sort_paths()
{
    for (size_t i = 1; i < g_path_count; ++i)
    {
        char current[SOUND_SELECTOR_PATH_MAX];
        const bool jukebox = g_jukebox[i];
        strlcpy(current, g_paths[i], sizeof(current));
        size_t destination = i;
        while (destination > 0 &&
               strcasecmp(
                   g_paths[destination - 1], current) > 0)
        {
            strlcpy(
                g_paths[destination],
                g_paths[destination - 1],
                SOUND_SELECTOR_PATH_MAX);
            g_jukebox[destination] = g_jukebox[destination - 1];
            --destination;
        }
        strlcpy(
            g_paths[destination], current,
            SOUND_SELECTOR_PATH_MAX);
        g_jukebox[destination] = jukebox;
    }
}

static size_t find_path(const char *path)
{
    if (!path || !path[0])
        return SIZE_MAX;
    for (size_t i = 0; i < g_path_count; ++i)
    {
        if (strcasecmp(g_paths[i], path) == 0)
            return i;
    }
    return SIZE_MAX;
}

static const char *relative_name(const char *path)
{
    if (!path)
        return "";
    const char *name = strrchr(path, '/');
    return name ? name + 1 : path;
}

static void format_display_name(
    const char *path, char *name, size_t name_size)
{
    if (!name || name_size == 0)
        return;

    strlcpy(name, relative_name(path), name_size);
    const size_t length = strlen(name);
    if (length >= 4 &&
        strcasecmp(name + length - 4, ".mp3") == 0)
    {
        name[length - 4] = '\0';
    }
}

static void update_selection_visuals(
    SoundSelector *selector, bool scroll_to_selected)
{
    if (!selector)
        return;

    for (size_t i = 0; i < g_path_count; ++i)
    {
        if (!selector->items[i])
            continue;
        if (i == selector->selected)
            lv_obj_add_state(
                selector->items[i], LV_STATE_CHECKED);
        else
            lv_obj_remove_state(
                selector->items[i], LV_STATE_CHECKED);
    }

    if (scroll_to_selected &&
        selector->selected < g_path_count &&
        selector->items[selector->selected])
    {
        lv_obj_scroll_to_view(
            selector->items[selector->selected], LV_ANIM_OFF);
    }
}

static void selection_event(lv_event_t *event)
{
    SoundSelector *selector =
        (SoundSelector *)lv_event_get_user_data(event);
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    if (!selector || !item)
        return;

    const size_t selected =
        (size_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >= g_path_count)
        return;

    selector->selected = selected;
    update_selection_visuals(selector, false);
    if (selector->changed_callback)
    {
        selector->changed_callback(
            g_paths[selected], selector->user_data);
    }
}

static void play_event(lv_event_t *event)
{
    SoundSelector *selector =
        (SoundSelector *)lv_event_get_user_data(event);
    if (!selector || !selector->preview ||
        selector->selected >= g_path_count)
    {
        return;
    }
    selector->preview->previewSound(
        g_paths[selector->selected],
        selector->preview_volume);
}

static uint8_t normalize_preview_volume(uint8_t volume)
{
    return audio_volume_nearest_level(volume);
}

static void update_preview_volume_label(
    SoundSelector *selector)
{
    if (!selector)
        return;
    snprintf(
        selector->preview_volume_text,
        sizeof(selector->preview_volume_text),
        "%u%%", (unsigned)selector->preview_volume);
    if (selector->volume_label)
        lv_label_set_text(
            selector->volume_label,
            selector->preview_volume_text);
}

static void volume_event(lv_event_t *event)
{
    SoundSelector *selector =
        (SoundSelector *)lv_event_get_user_data(event);
    if (!selector)
        return;

    size_t next = 0;
    for (size_t i = 0; i < kAudioVolumeLevelCount; ++i)
    {
        if (selector->preview_volume == kAudioVolumeLevels[i])
        {
            next = (i + 1) % kAudioVolumeLevelCount;
            break;
        }
    }
    selector->preview_volume = kAudioVolumeLevels[next];
    update_preview_volume_label(selector);
}

static lv_obj_t *create_side_button(
    lv_obj_t *parent, lv_align_t alignment)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_set_size(button, kPlayWidth, kControlHeight);
    lv_obj_align(
        button, alignment, -kHorizontalInset, 0);
    lv_obj_set_style_bg_color(button, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(button, lv_color_black(), 0);
    lv_obj_set_style_border_color(button, lv_color_black(), 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_radius(button, 4, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_outline_width(button, 0, 0);
    lv_obj_set_style_bg_color(
        button, lv_color_black(), LV_STATE_PRESSED);
    lv_obj_set_style_text_color(
        button, lv_color_white(), LV_STATE_PRESSED);
    return button;
}

static lv_obj_t *create_play_button(
    lv_obj_t *parent, SoundSelector *selector)
{
    lv_obj_t *button =
        create_side_button(parent, LV_ALIGN_TOP_RIGHT);
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, LV_SYMBOL_PLAY);
    lv_obj_set_style_text_font(label, LV_FONT_DEFAULT, 0);
    lv_obj_center(label);

    lv_obj_add_event_cb(
        button, play_event, LV_EVENT_CLICKED, selector);
    selector->play_label = label;
    return button;
}

static lv_obj_t *create_volume_button(
    lv_obj_t *parent, SoundSelector *selector)
{
    lv_obj_t *button =
        create_side_button(parent, LV_ALIGN_BOTTOM_RIGHT);
    lv_obj_t *label = lv_label_create(button);
    lv_obj_set_style_text_font(label, &lv_font_chicago_8, 0);
    lv_obj_center(label);

    lv_obj_add_event_cb(
        button, volume_event, LV_EVENT_CLICKED, selector);
    selector->volume_label = label;
    update_preview_volume_label(selector);
    return button;
}
}

void SoundSelector::scan()
{
    g_path_count = 0;
    fs::File root = LittleFS.open("/");
    if (root && root.isDirectory())
        scan_directory(root);
    root.close();
    sort_paths();
    g_scanned = true;
    Serial.printf(
        "Sound selector: %u MP3 file(s) in LittleFS\n",
        (unsigned)g_path_count);
}

void SoundSelector::begin(
    lv_obj_t *parent,
    const char *selected_path,
    uint8_t preview_volume,
    SoundPreviewSink &preview_sink,
    SoundSelectorChangedCallback changed_callback,
    void *user_data)
{
    SoundSelector *selector = this;
    if (!parent)
        return;
    if (!g_scanned)
        scan();

    *selector = SoundSelector{};
    selector->preview = &preview_sink;
    selector->preview_volume =
        normalize_preview_volume(preview_volume);
    selector->changed_callback = changed_callback;
    selector->user_data = user_data;

    selector->list = lv_list_create(parent);
    lv_obj_set_size(
        selector->list, kListWidth, kSelectorHeight);
    lv_obj_align(
        selector->list, LV_ALIGN_LEFT_MID,
        kHorizontalInset, 0);
    selector_list_style_container(selector->list);

    for (size_t i = 0; i < g_path_count; ++i)
    {
        char display_name[SOUND_SELECTOR_PATH_MAX];
        format_display_name(
            g_paths[i], display_name, sizeof(display_name));
        lv_obj_t *item = lv_list_add_button(
            selector->list, nullptr, display_name);
        selector->items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, selection_event, LV_EVENT_CLICKED, selector);
    }

    if (g_path_count == 0)
    {
        lv_obj_t *empty = lv_label_create(selector->list);
        selector->empty_label = empty;
        lv_label_set_text(empty, tr("No MP3 files in LittleFS"));
        lv_obj_set_style_text_font(
            empty, &lv_font_chicago_8, 0);
        lv_obj_center(empty);
    }

    selector->play_button =
        create_play_button(parent, selector);
    selector->volume_button =
        create_volume_button(parent, selector);
    if (g_path_count == 0)
    {
        lv_obj_add_state(
            selector->play_button, LV_STATE_DISABLED);
        lv_obj_add_state(
            selector->volume_button, LV_STATE_DISABLED);
    }

    setPath(selected_path);
}

void SoundSelector::setPath(const char *path)
{
    size_t selected = find_path(path);
    if (selected == SIZE_MAX)
        selected = find_path("/quack.mp3");
    if (selected == SIZE_MAX && g_path_count > 0)
        selected = 0;

    this->selected = selected;
    update_selection_visuals(this, true);
}

const char *SoundSelector::path() const
{
    if (selected >= g_path_count)
        return nullptr;
    return g_paths[selected];
}

void SoundSelector::setPreviewVolume(uint8_t volume)
{
    preview_volume = normalize_preview_volume(volume);
    update_preview_volume_label(this);
}

void SoundSelector::reload(const char *selected_path)
{
    lv_obj_t *parent = list ? lv_obj_get_parent(list) : nullptr;
    if (!parent)
        return;

    const uint8_t saved_volume = preview_volume;
    const SoundSelectorChangedCallback saved_changed_callback =
        changed_callback;
    SoundPreviewSink &saved_preview = *preview;
    void *const saved_user_data = user_data;

    if (list)
        lv_obj_delete(list);
    if (play_button)
        lv_obj_delete(play_button);
    if (volume_button)
        lv_obj_delete(volume_button);

    scan();
    begin(
        parent, selected_path, saved_volume, saved_preview,
        saved_changed_callback, saved_user_data);
}

void SoundSelector::refreshLanguage()
{
    if (play_label)
        lv_label_set_text(play_label, LV_SYMBOL_PLAY);
    if (empty_label)
    {
        lv_label_set_text(
            empty_label,
            tr("No MP3 files in LittleFS"));
    }
}

bool SoundSelector::isStockPath(const char *path)
{
    return path && (!strcmp(path, "/quack.mp3") || !strcmp(path, "/startup.mp3") ||
                    !strcmp(path, "/floppy.mp3"));
}

const char *SoundSelector::preferencePath(const char *path, const char *fallback_path)
{
    return isStockPath(path) ? path : resolvePath(path, fallback_path);
}

const char *SoundSelector::resolvePath(
    const char *path, const char *fallback_path)
{
    if (!g_scanned)
        scan();

    size_t selected = find_path(path);
    if (selected != SIZE_MAX)
        return g_paths[selected];
    selected = find_path(fallback_path);
    if (selected != SIZE_MAX)
        return g_paths[selected];
    return g_path_count > 0 ? g_paths[0] : fallback_path;
}

const char *SoundSelector::displayName(const char *path)
{
    static char display_name[SOUND_SELECTOR_PATH_MAX];
    format_display_name(
        resolvePath(path, "/quack.mp3"),
        display_name, sizeof(display_name));
    return display_name;
}

size_t SoundSelector::count()
{
    if (!g_scanned)
        scan();
    return g_path_count;
}

const char *SoundSelector::pathAt(size_t index)
{
    if (!g_scanned)
        scan();
    return index < g_path_count ? g_paths[index] : nullptr;
}

const char *SoundSelector::jukeboxPathAt(size_t index)
{
    const char *path = pathAt(index);
    return path && g_jukebox[index] ? path : nullptr;
}
