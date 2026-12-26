#include "view_actions.h"

void set_checked_button(lv_obj_t *matrix, uint32_t selected)
{
    if (!matrix)
        return;
    lv_buttonmatrix_clear_button_ctrl_all(
        matrix, LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_button_ctrl(
        matrix, selected, LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_selected_button(matrix, selected);
}

void update_language_selection(UiContext &ctx, bool scroll_to_selected)
{
    const uint32_t selected =
        (uint32_t)localization_get_language();
    for (uint32_t i = 0; i < UI_LANGUAGE_COUNT; ++i)
    {
        lv_obj_t *item = ctx.boot.language_items[i];
        if (!item)
            continue;
        if (i == selected)
            lv_obj_add_state(item, LV_STATE_CHECKED);
        else
            lv_obj_remove_state(item, LV_STATE_CHECKED);
    }

    if (scroll_to_selected &&
        selected < UI_LANGUAGE_COUNT &&
        ctx.boot.language_items[selected])
    {
        lv_obj_scroll_to_view(
            ctx.boot.language_items[selected],
            LV_ANIM_OFF);
    }
}

static String filesystem_clockface_name(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() <
         AppSettings::kCustomClockFaceNameMax - 1; ++i)
    {
        const char value = source[i];
        if ((value >= 'a' && value <= 'z') ||
            (value >= '0' && value <= '9') || value == '_' || value == '-')
            name += value;
        else
            return String();
    }
    return name;
}

static void clock_face_event(lv_event_t *event);

void update_clock_face_selection(UiContext &ctx, bool scroll_to_selected)
{
    lv_obj_clean(ctx.boot.clock_face_options);
    ctx.boot.clock_face_count = 0;
    File directory = LittleFS.open("/clockface");
    if (directory && directory.isDirectory())
    {
        for (File entry = directory.openNextFile(); entry &&
             ctx.boot.clock_face_count < kFilesystemClockFaceMax;
             entry = directory.openNextFile())
        {
            if (!entry.isDirectory())
                continue;
            const String path = entry.name();
            const int slash = path.lastIndexOf("/");
            const String name = filesystem_clockface_name(
                slash >= 0 ? path.substring(slash + 1) : path);
            const String project_path = String("/clockface/") +
                name + "/clockface.json";
            File project = name.length()
                ? LittleFS.open(project_path.c_str(), "r") : File();
            if (!project)
                continue;
            JsonDocument document;
            const bool valid = !deserializeJson(document, project);
            project.close();
            if (!valid)
                continue;
            const uint8_t index = ctx.boot.clock_face_count++;
            strlcpy(ctx.boot.clock_face_names[index], name.c_str(),
                sizeof(ctx.boot.clock_face_names[index]));
            JsonVariantConst name_value = document["name"];
            const char *display_name = name_value.is<const char *>()
                ? name_value.as<const char *>() : nullptr;
            strlcpy(ctx.boot.clock_face_labels[index],
                display_name && display_name[0] ? display_name : tr("Unnamed face"),
                sizeof(ctx.boot.clock_face_labels[index]));
            lv_obj_t *item = lv_list_add_button(
                ctx.boot.clock_face_options, nullptr,
                ctx.boot.clock_face_labels[index]);
            ctx.boot.clock_face_items[index] = item;
            selector_list_style_item(item);
            lv_obj_t *item_label = lv_obj_get_child(item, 0);
            if (item_label)
                lv_label_set_text(item_label,
                    ctx.boot.clock_face_labels[index]);
            lv_obj_set_user_data(item, (void *)(uintptr_t)index);
            lv_obj_add_event_cb(item, clock_face_event, LV_EVENT_CLICKED, &ctx);
            if (!strcmp(name.c_str(), ctx.settings.custom_clock_face))
                lv_obj_add_state(item, LV_STATE_CHECKED);
        }
        directory.close();
    }
    if (scroll_to_selected)
        for (uint8_t i = 0; i < ctx.boot.clock_face_count; ++i)
            if (!strcmp(ctx.boot.clock_face_names[i],
                        ctx.settings.custom_clock_face))
                lv_obj_scroll_to_view(ctx.boot.clock_face_items[i], LV_ANIM_OFF);
}

void UiShell::updateMenuTitles()
{
    if (!ctx.shell.menu_titles)
        return;

    char titles[96];
    snprintf(
        titles, sizeof(titles), "%s  %s  %s  %s",
        tr("File"), tr("Edit"), tr("View"), tr("Special"));
    lv_label_set_text(ctx.shell.menu_titles, titles);
}

void UiShell::updateBootMessage()
{
    if (ctx.shell.boot_message)
        lv_label_set_text(
            ctx.shell.boot_message, tr("Welcome to Macintosh."));
}

void update_regional_options_ui(UiContext &ctx)
{
    set_checked_button(
        ctx.boot.date_format_options,
        static_cast<uint32_t>(ctx.settings.date_format));
    if (ctx.boot.regional_hour_label)
        lv_label_set_text(
            ctx.boot.regional_hour_label,
            ctx.settings.time_format.hour_format == HourFormat::Hour12
                ? tr("12-hour")
                : tr("24-hour"));
    if (ctx.boot.regional_temperature_label)
        lv_label_set_text(
            ctx.boot.regional_temperature_label,
            ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
                ? "°F"
                : "°C");
    if (ctx.boot.regional_seconds_label)
        lv_label_set_text_fmt(ctx.boot.regional_seconds_label,
            tr("Show seconds: %s"),
            tr(ctx.settings.time_format.show_seconds ? "On" : "Off"));
}

void update_face_customization_options_ui(UiContext &ctx)
{
    static const char *const speeds[] = {"Slow", "Normal", "Fast"};
    if (ctx.boot.flip_speed_label)
        lv_label_set_text_fmt(ctx.boot.flip_speed_label,
            tr("Animation: %s"), tr(speeds[static_cast<uint8_t>(
                ctx.settings.face_customization.flip_speed)]));
    if (ctx.boot.colon_blink_label)
        lv_label_set_text_fmt(ctx.boot.colon_blink_label,
            tr("Blink: %s"), tr(
                ctx.settings.face_customization.colon_blink == ColonBlinkInterval::None
                    ? "No" : "Yes"));
    if (ctx.boot.continuous_seconds_label)
        lv_label_set_text_fmt(ctx.boot.continuous_seconds_label,
            tr("Continuous: %s"), tr(
                ctx.settings.face_customization.continuous_seconds
                    ? "Yes" : "No"));
}

void update_boot_translation_maps(UiContext &ctx)
{
    ctx.brightness_map[0] = tr("Latest");
    ctx.brightness_map[1] = tr("Lowest");
    ctx.brightness_map[2] = tr("Highest");
    ctx.brightness_map[3] = "";
    ctx.screensaver_delay_map[0] = tr("1 min");
    ctx.screensaver_delay_map[1] = tr("5 min");
    ctx.screensaver_delay_map[2] = tr("10 min");
    ctx.screensaver_delay_map[3] = tr("30 min");
    ctx.screensaver_delay_map[4] = "";
    ctx.night_enabled_map[0] = tr("Disabled");
    ctx.night_enabled_map[1] = tr("Enabled");
    ctx.night_enabled_map[2] = "";
    ctx.night_screen_map[0] = tr("Dim only");
    ctx.night_screen_map[1] = tr("Screen off");
    ctx.night_screen_map[2] = "";
    ctx.chime_mode_map[0] = tr("Off");
    ctx.chime_mode_map[1] = "\n";
    ctx.chime_mode_map[2] = tr("Hourly");
    ctx.chime_mode_map[3] = "\n";
    ctx.chime_mode_map[4] = tr("Quarter hour");
    ctx.chime_mode_map[5] = "";
    ctx.chime_quiet_map[0] = tr("Disabled");
    ctx.chime_quiet_map[1] = tr("Enabled");
    ctx.chime_quiet_map[2] = "";
    ctx.wifi_enabled_map[0] = tr("Off");
    ctx.wifi_enabled_map[1] = tr("On");
    ctx.wifi_enabled_map[2] = "";
}

void update_night_options_ui(UiContext &ctx)
{
    snprintf(ctx.night_start_text, sizeof(ctx.night_start_text),
             "%02u:00", (unsigned)ctx.settings.night_mode.start_hour);
    snprintf(ctx.night_end_text, sizeof(ctx.night_end_text),
             "%02u:00", (unsigned)ctx.settings.night_mode.end_hour);
    snprintf(ctx.night_off_text, sizeof(ctx.night_off_text),
             "%02u:00", (unsigned)ctx.settings.night_mode.screen_off_hour);

    if (ctx.boot.night_start_options)
    {
        lv_buttonmatrix_set_map(
            ctx.boot.night_start_options, ctx.night_start_map);
        lv_buttonmatrix_set_map(
            ctx.boot.night_end_options, ctx.night_end_map);
        lv_buttonmatrix_set_map(
            ctx.boot.night_off_options, ctx.night_off_map);
        set_checked_button(
            ctx.boot.night_enabled_options,
            ctx.settings.night_mode.enabled ? 1 : 0);
        set_checked_button(
            ctx.boot.night_screen_options,
            ctx.settings.night_mode.screen_off_enabled ? 1 : 0);
    }
}

void update_chime_options_ui(UiContext &ctx)
{
    snprintf(
        ctx.chime_quiet_start_text,
        sizeof(ctx.chime_quiet_start_text),
        "%02u:00", (unsigned)ctx.settings.chime.quiet_start_hour);
    snprintf(
        ctx.chime_quiet_end_text,
        sizeof(ctx.chime_quiet_end_text),
        "%02u:00", (unsigned)ctx.settings.chime.quiet_end_hour);

    if (!ctx.boot.chime_mode_options)
        return;
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_start_options,
        ctx.chime_quiet_start_map);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_end_options,
        ctx.chime_quiet_end_map);
    set_checked_button(
        ctx.boot.chime_mode_options, (uint32_t)ctx.settings.chime.mode);
    ctx.boot.chime_sound_selector.setPath(
        ctx.chime_sound_path);
    ctx.boot.chime_sound_selector.setPreviewVolume(
        audio_volume_from_index(ctx.settings.chime.volume));
    set_checked_button(
        ctx.boot.chime_volume_options, ctx.settings.chime.volume);
    set_checked_button(
        ctx.boot.chime_quiet_options,
        ctx.settings.chime.quiet_enabled ? 1 : 0);
}

void update_wifi_options_ui(UiContext &ctx)
{
    if (!ctx.boot.wifi_enabled_options)
        return;

    const WifiModeSnapshot wifi = ctx.app.wifi().snapshot();
    set_checked_button(
        ctx.boot.wifi_enabled_options,
        wifi.enabled ? 1 : 0);

    char status[144];
    if (!wifi.enabled)
    {
        snprintf(status, sizeof(status), "%s",
                 tr("Wi-Fi disabled\nClock remains fully offline"));
    }
    else if (!wifi.configured)
    {
        snprintf(status, sizeof(status), "%s",
                 tr("Setup required\nChoose Setup Wi-Fi below"));
    }
    else if (wifi.connected)
    {
        snprintf(status, sizeof(status), tr("Online: %s\n%s"),
                 wifi.location[0] ? wifi.location : wifi.city,
                 wifi.timezone[0]
                     ? wifi.timezone
                     : tr(wifi.status));
    }
    else
    {
        snprintf(status, sizeof(status), "%s\n%s",
                 wifi.ssid, tr(wifi.status));
    }
    lv_label_set_text(ctx.boot.wifi_status, status);
    if (ctx.boot.maintenance_label)
        lv_label_set_text(ctx.boot.maintenance_label,
            ctx.app.controlPanel().maintenanceAllowed() ? tr("Lock Web") : tr("Web: 5 min"));
}

void language_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >= UI_LANGUAGE_COUNT)
        return;
    ctx.settings.language = (UiLanguage)selected;
    localization_set_language(ctx.settings.language);
    ctx.app.settingsStore().saveLanguage(ctx.settings.language);
    refresh_language_ui(ctx);
}

static void apply_time_format_change(UiContext &ctx)
{
    if (!ctx.app.settingsStore().saveTimeFormat(ctx.settings.time_format))
    {
        Serial.println("Failed to save time format");
        ctx.settings.time_format = ctx.app.settingsStore().load().time_format;
    }
    ctx.clock.last_second = -1;
    ctx.clock.last_update_ms = 0;
    update_regional_options_ui(ctx);
}

void date_format_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= UI_DATE_FORMAT_COUNT)
        return;
    ctx.settings.date_format = static_cast<UiDateFormat>(selected);
    ctx.app.settingsStore().saveDateFormat(ctx.settings.date_format);
    ctx.app.dateTimeEditor().setDateFormat(ctx.settings.date_format);
    ctx.boot.refreshDateTime();
    update_regional_options_ui(ctx);
}

void regional_hour_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.time_format.hour_format =
        ctx.settings.time_format.hour_format == HourFormat::Hour12
            ? HourFormat::Hour24
            : HourFormat::Hour12;
    apply_time_format_change(ctx);
}

void regional_temperature_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.temperature_unit =
        ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
            ? UI_TEMPERATURE_CELSIUS
            : UI_TEMPERATURE_FAHRENHEIT;
    ctx.app.settingsStore().saveTemperatureUnit(ctx.settings.temperature_unit);
    update_regional_options_ui(ctx);
}

void regional_seconds_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.time_format.show_seconds = !ctx.settings.time_format.show_seconds;
    apply_time_format_change(ctx);
}

static void clock_face_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >= ctx.boot.clock_face_count)
        return;
    strlcpy(ctx.settings.custom_clock_face,
        ctx.boot.clock_face_names[selected],
        sizeof(ctx.settings.custom_clock_face));
    ctx.app.settingsStore().saveCustomClockFace(ctx.settings.custom_clock_face);
    update_clock_face_selection(ctx, false);
}

static void apply_face_customization_change(UiContext &ctx)
{
    if (!ctx.app.settingsStore().saveFaceCustomization(ctx.settings.face_customization))
    {
        Serial.println("Failed to save clock face customization");
        ctx.settings.face_customization = ctx.app.settingsStore().load().face_customization;
    }
    ctx.clock.last_second = -1;
    ctx.clock.last_update_ms = 0;
    update_face_customization_options_ui(ctx);
}

void flip_speed_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.face_customization.flip_speed =
        static_cast<FlipAnimationSpeed>((static_cast<uint8_t>(
            ctx.settings.face_customization.flip_speed) + 1) %
            static_cast<uint8_t>(FlipAnimationSpeed::Count));
    apply_face_customization_change(ctx);
}


void colon_blink_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.face_customization.colon_blink =
        ctx.settings.face_customization.colon_blink == ColonBlinkInterval::None
            ? ColonBlinkInterval::OneSecond : ColonBlinkInterval::None;
    apply_face_customization_change(ctx);
}

void continuous_seconds_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.face_customization.continuous_seconds =
        !ctx.settings.face_customization.continuous_seconds;
    apply_face_customization_change(ctx);
}

const char *screensaver_mode_text(ScreensaverMode mode)
{
    static const char *names[] = {
        "Off", "After Dark", "Stars", "Mac Logo", "Matrix", "Pipes",
        "Clocks", "Random", "Flying Toasters", "Marquee Message",
        "Digital Rain Clock", "Mystify", "Aquarium", "Game of Life",
        "Maze", "Error Parade", "Rainy Window", "Fireworks",
        "Photo Slideshow", "Saver Studio"};
    const uint8_t index = static_cast<uint8_t>(mode);
    return tr(index < SCREENSAVER_MODE_COUNT ? names[index] : names[0]);
}

void update_screensaver_mode_button(UiContext &ctx, bool scroll_to_selected)
{
    const uint8_t selected =
        static_cast<uint8_t>(ctx.settings.screensaver_mode);
    for (uint8_t i = 0; i < SCREENSAVER_MODE_COUNT; ++i)
    {
        lv_obj_t *item = ctx.boot.screensaver_items[i];
        if (!item)
            continue;
        lv_obj_t *label = lv_obj_get_child(item, 0);
        if (label)
        {
            lv_label_set_text(
                label,
                screensaver_mode_text(
                    static_cast<ScreensaverMode>(i)));
        }
        if (i == selected)
            lv_obj_add_state(item, LV_STATE_CHECKED);
        else
            lv_obj_remove_state(item, LV_STATE_CHECKED);
    }

    if (scroll_to_selected && selected < SCREENSAVER_MODE_COUNT &&
        ctx.boot.screensaver_items[selected])
    {
        lv_obj_scroll_to_view(
            ctx.boot.screensaver_items[selected],
            LV_ANIM_OFF);
    }
}

void screensaver_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint8_t selected = static_cast<uint8_t>(
        (uintptr_t)lv_obj_get_user_data(item));
    if (selected >= SCREENSAVER_MODE_COUNT)
        return;
    ctx.settings.screensaver_mode = static_cast<ScreensaverMode>(selected);
    ctx.app.settingsStore().saveScreensaverMode(ctx.settings.screensaver_mode);
    update_screensaver_mode_button(ctx, false);
}

void screensaver_delay_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >=
        sizeof(ctx.screensaver_delays_minutes) /
            sizeof(ctx.screensaver_delays_minutes[0]))
    {
        return;
    }
    ctx.settings.screensaver_delay_index = (uint8_t)selected;
    ctx.app.settingsStore().saveScreensaverDelay(
        ctx.settings.screensaver_delay_index);

    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        if (ctx.boot.screensaver_delay_items[i])
        {
            if (i == selected)
            {
                lv_obj_add_state(
                    ctx.boot.screensaver_delay_items[i],
                    LV_STATE_CHECKED);
            }
            else
            {
                lv_obj_remove_state(
                    ctx.boot.screensaver_delay_items[i],
                    LV_STATE_CHECKED);
            }
        }
    }
}

void update_screensaver_delay_selection(UiContext &ctx,
    bool scroll_to_selected)
{
    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        lv_obj_t *item =
            ctx.boot.screensaver_delay_items[i];
        if (!item)
            continue;
        lv_obj_t *label = lv_obj_get_child(item, 0);
        if (label)
            lv_label_set_text(label, ctx.screensaver_delay_map[i]);
        if (i == ctx.settings.screensaver_delay_index)
            lv_obj_add_state(item, LV_STATE_CHECKED);
        else
            lv_obj_remove_state(item, LV_STATE_CHECKED);
    }

    if (scroll_to_selected &&
        ctx.settings.screensaver_delay_index < kScreensaverDelayCount &&
        ctx.boot.screensaver_delay_items[
            ctx.settings.screensaver_delay_index])
    {
        lv_obj_scroll_to_view(
            ctx.boot.screensaver_delay_items[
                ctx.settings.screensaver_delay_index],
            LV_ANIM_OFF);
    }
}

void chime_mode_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= CHIME_MODE_COUNT)
        return;
    ctx.settings.chime.mode = (ChimeMode)selected;
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
}

void chime_sound_changed(
    const char *path, void *user_data)
{
    auto &ctx = *static_cast<UiContext *>(user_data);
    if (!path)
        return;
    strlcpy(
        ctx.chime_sound_path, path,
        sizeof(ctx.chime_sound_path));
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
}

void chime_volume_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= kAudioVolumeLevelCount)
    {
        return;
    }
    ctx.settings.chime.volume = (uint8_t)selected;
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
    ctx.boot.chime_sound_selector.setPreviewVolume(
        audio_volume_from_index(ctx.settings.chime.volume));
}

void chime_quiet_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ctx.settings.chime.quiet_enabled = selected == 1;
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
}

void chime_quiet_start_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ctx.settings.chime.quiet_start_hour = adjusted_hour(
        ctx.settings.chime.quiet_start_hour, selected == 0 ? -1 : 1);
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
    update_chime_options_ui(ctx);
}

void chime_quiet_end_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ctx.settings.chime.quiet_end_hour = adjusted_hour(
        ctx.settings.chime.quiet_end_hour, selected == 0 ? -1 : 1);
    ctx.app.settingsStore().saveChime(ctx.settings.chime, ctx.chime_sound_path);
    update_chime_options_ui(ctx);
}

void night_enabled_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ctx.settings.night_mode.enabled = selected == 1;
    ctx.app.settingsStore().saveNightMode(ctx.settings.night_mode);
}

void night_screen_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ctx.settings.night_mode.screen_off_enabled = selected == 1;
    ctx.app.settingsStore().saveNightMode(ctx.settings.night_mode);
}

void night_start_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ctx.settings.night_mode.start_hour =
        adjusted_hour(ctx.settings.night_mode.start_hour, selected == 0 ? -1 : 1);
    ctx.app.settingsStore().saveNightMode(ctx.settings.night_mode);
    update_night_options_ui(ctx);
}

void night_end_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ctx.settings.night_mode.end_hour =
        adjusted_hour(ctx.settings.night_mode.end_hour, selected == 0 ? -1 : 1);
    ctx.app.settingsStore().saveNightMode(ctx.settings.night_mode);
    update_night_options_ui(ctx);
}

void night_off_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ctx.settings.night_mode.screen_off_hour =
        adjusted_hour(
            ctx.settings.night_mode.screen_off_hour, selected == 0 ? -1 : 1);
    ctx.app.settingsStore().saveNightMode(ctx.settings.night_mode);
    update_night_options_ui(ctx);
}

void wifi_enabled_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ctx.app.wifi().setEnabled(selected == 1);
    update_wifi_options_ui(ctx);
}

void boot_brightness_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected = lv_buttonmatrix_get_selected_button(options);
    if (selected <= static_cast<uint32_t>(BOOT_BRIGHTNESS_HIGHEST))
        apply_boot_brightness(ctx, (BootBrightness)selected, true);
}
