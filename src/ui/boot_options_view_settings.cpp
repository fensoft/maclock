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

void update_language_selection(bool scroll_to_selected)
{
    const uint32_t selected =
        (uint32_t)localization_get_language();
    for (uint32_t i = 0; i < UI_LANGUAGE_COUNT; ++i)
    {
        lv_obj_t *item = ui().boot.language_items[i];
        if (!item)
            continue;
        if (i == selected)
            lv_obj_add_state(item, LV_STATE_CHECKED);
        else
            lv_obj_remove_state(item, LV_STATE_CHECKED);
    }

    if (scroll_to_selected &&
        selected < UI_LANGUAGE_COUNT &&
        ui().boot.language_items[selected])
    {
        lv_obj_scroll_to_view(
            ui().boot.language_items[selected],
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

void update_clock_face_selection(bool scroll_to_selected)
{
    lv_obj_clean(ui().boot.clock_face_options);
    ui().boot.clock_face_count = 0;
    File directory = LittleFS.open("/clockface");
    if (directory && directory.isDirectory())
    {
        for (File entry = directory.openNextFile(); entry &&
             ui().boot.clock_face_count < kFilesystemClockFaceMax;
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
            const uint8_t index = ui().boot.clock_face_count++;
            strlcpy(ui().boot.clock_face_names[index], name.c_str(),
                sizeof(ui().boot.clock_face_names[index]));
            JsonVariantConst name_value = document["name"];
            const char *display_name = name_value.is<const char *>()
                ? name_value.as<const char *>() : nullptr;
            strlcpy(ui().boot.clock_face_labels[index],
                display_name && display_name[0] ? display_name : tr("Unnamed face"),
                sizeof(ui().boot.clock_face_labels[index]));
            lv_obj_t *item = lv_list_add_button(
                ui().boot.clock_face_options, nullptr,
                ui().boot.clock_face_labels[index]);
            ui().boot.clock_face_items[index] = item;
            selector_list_style_item(item);
            lv_obj_t *item_label = lv_obj_get_child(item, 0);
            if (item_label)
                lv_label_set_text(item_label,
                    ui().boot.clock_face_labels[index]);
            lv_obj_set_user_data(item, (void *)(uintptr_t)index);
            lv_obj_add_event_cb(item, clock_face_event, LV_EVENT_CLICKED, nullptr);
            if (!strcmp(name.c_str(), ui().settings.custom_clock_face))
                lv_obj_add_state(item, LV_STATE_CHECKED);
        }
        directory.close();
    }
    if (scroll_to_selected)
        for (uint8_t i = 0; i < ui().boot.clock_face_count; ++i)
            if (!strcmp(ui().boot.clock_face_names[i],
                        ui().settings.custom_clock_face))
                lv_obj_scroll_to_view(ui().boot.clock_face_items[i], LV_ANIM_OFF);
}

void UiShell::updateMenuTitles()
{
    if (!ui().shell.menu_titles)
        return;

    char titles[96];
    snprintf(
        titles, sizeof(titles), "%s  %s  %s  %s",
        tr("File"), tr("Edit"), tr("View"), tr("Special"));
    lv_label_set_text(ui().shell.menu_titles, titles);
}

void UiShell::updateBootMessage()
{
    if (ui().shell.boot_message)
        lv_label_set_text(
            ui().shell.boot_message, tr("Welcome to Macintosh."));
}

void update_regional_options_ui()
{
    set_checked_button(
        ui().boot.date_format_options,
        static_cast<uint32_t>(ui().settings.date_format));
    if (ui().boot.regional_hour_label)
        lv_label_set_text(
            ui().boot.regional_hour_label,
            ui().settings.time_format.hour_format == HourFormat::Hour12
                ? tr("12-hour")
                : tr("24-hour"));
    if (ui().boot.regional_temperature_label)
        lv_label_set_text(
            ui().boot.regional_temperature_label,
            ui().settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
                ? "°F"
                : "°C");
    if (ui().boot.regional_seconds_label)
        lv_label_set_text_fmt(ui().boot.regional_seconds_label,
            tr("Show seconds: %s"),
            tr(ui().settings.time_format.show_seconds ? "On" : "Off"));
}

void update_face_customization_options_ui()
{
    static const char *const speeds[] = {"Slow", "Normal", "Fast"};
    if (ui().boot.flip_speed_label)
        lv_label_set_text_fmt(ui().boot.flip_speed_label,
            tr("Animation: %s"), tr(speeds[static_cast<uint8_t>(
                ui().settings.face_customization.flip_speed)]));
    if (ui().boot.colon_blink_label)
        lv_label_set_text_fmt(ui().boot.colon_blink_label,
            tr("Blink: %s"), tr(
                ui().settings.face_customization.colon_blink == ColonBlinkInterval::None
                    ? "No" : "Yes"));
    if (ui().boot.continuous_seconds_label)
        lv_label_set_text_fmt(ui().boot.continuous_seconds_label,
            tr("Continuous: %s"), tr(
                ui().settings.face_customization.continuous_seconds
                    ? "Yes" : "No"));
}

void update_boot_translation_maps()
{
    ui().brightness_map[0] = tr("Latest");
    ui().brightness_map[1] = tr("Lowest");
    ui().brightness_map[2] = tr("Highest");
    ui().brightness_map[3] = "";
    ui().screensaver_delay_map[0] = tr("1 min");
    ui().screensaver_delay_map[1] = tr("5 min");
    ui().screensaver_delay_map[2] = tr("10 min");
    ui().screensaver_delay_map[3] = tr("30 min");
    ui().screensaver_delay_map[4] = "";
    ui().night_enabled_map[0] = tr("Disabled");
    ui().night_enabled_map[1] = tr("Enabled");
    ui().night_enabled_map[2] = "";
    ui().night_screen_map[0] = tr("Dim only");
    ui().night_screen_map[1] = tr("Screen off");
    ui().night_screen_map[2] = "";
    ui().chime_mode_map[0] = tr("Off");
    ui().chime_mode_map[1] = "\n";
    ui().chime_mode_map[2] = tr("Hourly");
    ui().chime_mode_map[3] = "\n";
    ui().chime_mode_map[4] = tr("Quarter hour");
    ui().chime_mode_map[5] = "";
    ui().chime_quiet_map[0] = tr("Disabled");
    ui().chime_quiet_map[1] = tr("Enabled");
    ui().chime_quiet_map[2] = "";
    ui().wifi_enabled_map[0] = tr("Off");
    ui().wifi_enabled_map[1] = tr("On");
    ui().wifi_enabled_map[2] = "";
}

void update_night_options_ui()
{
    snprintf(ui().night_start_text, sizeof(ui().night_start_text),
             "%02u:00", (unsigned)ui().settings.night_mode.start_hour);
    snprintf(ui().night_end_text, sizeof(ui().night_end_text),
             "%02u:00", (unsigned)ui().settings.night_mode.end_hour);
    snprintf(ui().night_off_text, sizeof(ui().night_off_text),
             "%02u:00", (unsigned)ui().settings.night_mode.screen_off_hour);

    if (ui().boot.night_start_options)
    {
        lv_buttonmatrix_set_map(
            ui().boot.night_start_options, ui().night_start_map);
        lv_buttonmatrix_set_map(
            ui().boot.night_end_options, ui().night_end_map);
        lv_buttonmatrix_set_map(
            ui().boot.night_off_options, ui().night_off_map);
        set_checked_button(
            ui().boot.night_enabled_options,
            ui().settings.night_mode.enabled ? 1 : 0);
        set_checked_button(
            ui().boot.night_screen_options,
            ui().settings.night_mode.screen_off_enabled ? 1 : 0);
    }
}

void update_chime_options_ui()
{
    snprintf(
        ui().chime_quiet_start_text,
        sizeof(ui().chime_quiet_start_text),
        "%02u:00", (unsigned)ui().settings.chime.quiet_start_hour);
    snprintf(
        ui().chime_quiet_end_text,
        sizeof(ui().chime_quiet_end_text),
        "%02u:00", (unsigned)ui().settings.chime.quiet_end_hour);

    if (!ui().boot.chime_mode_options)
        return;
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_start_options,
        ui().chime_quiet_start_map);
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_end_options,
        ui().chime_quiet_end_map);
    set_checked_button(
        ui().boot.chime_mode_options, (uint32_t)ui().settings.chime.mode);
    ui().boot.chime_sound_selector.setPath(
        ui().chime_sound_path);
    ui().boot.chime_sound_selector.setPreviewVolume(
        audio_volume_from_index(ui().settings.chime.volume));
    set_checked_button(
        ui().boot.chime_volume_options, ui().settings.chime.volume);
    set_checked_button(
        ui().boot.chime_quiet_options,
        ui().settings.chime.quiet_enabled ? 1 : 0);
}

void update_wifi_options_ui()
{
    if (!ui().boot.wifi_enabled_options)
        return;

    const WifiModeSnapshot wifi = ui().app.wifi().snapshot();
    set_checked_button(
        ui().boot.wifi_enabled_options,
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
    lv_label_set_text(ui().boot.wifi_status, status);
    if (ui().boot.maintenance_label)
        lv_label_set_text(ui().boot.maintenance_label,
            ui().app.controlPanel().maintenanceAllowed() ? tr("Lock Web") : tr("Web: 5 min"));
}

void language_event(lv_event_t *event)
{
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >= UI_LANGUAGE_COUNT)
        return;
    ui().settings.language = (UiLanguage)selected;
    localization_set_language(ui().settings.language);
    ui().app.settingsStore().saveLanguage(ui().settings.language);
    refresh_language_ui();
}

static void apply_time_format_change()
{
    if (!ui().app.settingsStore().saveTimeFormat(ui().settings.time_format))
    {
        Serial.println("Failed to save time format");
        ui().settings.time_format = ui().app.settingsStore().load().time_format;
    }
    ui().clock.last_second = -1;
    ui().clock.last_update_ms = 0;
    update_regional_options_ui();
}

void date_format_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= UI_DATE_FORMAT_COUNT)
        return;
    ui().settings.date_format = static_cast<UiDateFormat>(selected);
    ui().app.settingsStore().saveDateFormat(ui().settings.date_format);
    ui().app.dateTimeEditor().setDateFormat(ui().settings.date_format);
    ui().boot.refreshDateTime();
    update_regional_options_ui();
}

void regional_hour_event(lv_event_t *event)
{
    (void)event;
    ui().settings.time_format.hour_format =
        ui().settings.time_format.hour_format == HourFormat::Hour12
            ? HourFormat::Hour24
            : HourFormat::Hour12;
    apply_time_format_change();
}

void regional_temperature_event(lv_event_t *event)
{
    (void)event;
    ui().settings.temperature_unit =
        ui().settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
            ? UI_TEMPERATURE_CELSIUS
            : UI_TEMPERATURE_FAHRENHEIT;
    ui().app.settingsStore().saveTemperatureUnit(ui().settings.temperature_unit);
    update_regional_options_ui();
}

void regional_seconds_event(lv_event_t *event)
{
    (void)event;
    ui().settings.time_format.show_seconds = !ui().settings.time_format.show_seconds;
    apply_time_format_change();
}

static void clock_face_event(lv_event_t *event)
{
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >= ui().boot.clock_face_count)
        return;
    strlcpy(ui().settings.custom_clock_face,
        ui().boot.clock_face_names[selected],
        sizeof(ui().settings.custom_clock_face));
    ui().app.settingsStore().saveCustomClockFace(ui().settings.custom_clock_face);
    update_clock_face_selection(false);
}

static void apply_face_customization_change()
{
    if (!ui().app.settingsStore().saveFaceCustomization(ui().settings.face_customization))
    {
        Serial.println("Failed to save clock face customization");
        ui().settings.face_customization = ui().app.settingsStore().load().face_customization;
    }
    ui().clock.last_second = -1;
    ui().clock.last_update_ms = 0;
    update_face_customization_options_ui();
}

void flip_speed_event(lv_event_t *event)
{
    (void)event;
    ui().settings.face_customization.flip_speed =
        static_cast<FlipAnimationSpeed>((static_cast<uint8_t>(
            ui().settings.face_customization.flip_speed) + 1) %
            static_cast<uint8_t>(FlipAnimationSpeed::Count));
    apply_face_customization_change();
}


void colon_blink_event(lv_event_t *event)
{
    (void)event;
    ui().settings.face_customization.colon_blink =
        ui().settings.face_customization.colon_blink == ColonBlinkInterval::None
            ? ColonBlinkInterval::OneSecond : ColonBlinkInterval::None;
    apply_face_customization_change();
}

void continuous_seconds_event(lv_event_t *event)
{
    (void)event;
    ui().settings.face_customization.continuous_seconds =
        !ui().settings.face_customization.continuous_seconds;
    apply_face_customization_change();
}

const char *screensaver_mode_text(ScreensaverMode mode)
{
    static const char *names[] = {
        "Off", "After Dark", "Stars", "Mac Logo", "Matrix", "Pipes",
        "Clocks", "Random", "Flying Toasters", "Marquee Message",
        "Digital Rain Clock", "Mystify", "Aquarium", "Game of Life",
        "Maze", "Error Parade", "Rainy Window", "Fireworks",
        "Photo Slideshow"};
    const uint8_t index = static_cast<uint8_t>(mode);
    return tr(index < SCREENSAVER_MODE_COUNT ? names[index] : names[0]);
}

void update_screensaver_mode_button(bool scroll_to_selected)
{
    const uint8_t selected =
        static_cast<uint8_t>(ui().settings.screensaver_mode);
    for (uint8_t i = 0; i < SCREENSAVER_MODE_COUNT; ++i)
    {
        lv_obj_t *item = ui().boot.screensaver_items[i];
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
        ui().boot.screensaver_items[selected])
    {
        lv_obj_scroll_to_view(
            ui().boot.screensaver_items[selected],
            LV_ANIM_OFF);
    }
}

void screensaver_event(lv_event_t *event)
{
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint8_t selected = static_cast<uint8_t>(
        (uintptr_t)lv_obj_get_user_data(item));
    if (selected >= SCREENSAVER_MODE_COUNT)
        return;
    ui().settings.screensaver_mode = static_cast<ScreensaverMode>(selected);
    ui().app.settingsStore().saveScreensaverMode(ui().settings.screensaver_mode);
    update_screensaver_mode_button(false);
}

void screensaver_delay_event(lv_event_t *event)
{
    lv_obj_t *item = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        (uint32_t)(uintptr_t)lv_obj_get_user_data(item);
    if (selected >=
        sizeof(ui().screensaver_delays_minutes) /
            sizeof(ui().screensaver_delays_minutes[0]))
    {
        return;
    }
    ui().settings.screensaver_delay_index = (uint8_t)selected;
    ui().app.settingsStore().saveScreensaverDelay(
        ui().settings.screensaver_delay_index);

    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        if (ui().boot.screensaver_delay_items[i])
        {
            if (i == selected)
            {
                lv_obj_add_state(
                    ui().boot.screensaver_delay_items[i],
                    LV_STATE_CHECKED);
            }
            else
            {
                lv_obj_remove_state(
                    ui().boot.screensaver_delay_items[i],
                    LV_STATE_CHECKED);
            }
        }
    }
}

void update_screensaver_delay_selection(
    bool scroll_to_selected)
{
    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        lv_obj_t *item =
            ui().boot.screensaver_delay_items[i];
        if (!item)
            continue;
        lv_obj_t *label = lv_obj_get_child(item, 0);
        if (label)
            lv_label_set_text(label, ui().screensaver_delay_map[i]);
        if (i == ui().settings.screensaver_delay_index)
            lv_obj_add_state(item, LV_STATE_CHECKED);
        else
            lv_obj_remove_state(item, LV_STATE_CHECKED);
    }

    if (scroll_to_selected &&
        ui().settings.screensaver_delay_index < kScreensaverDelayCount &&
        ui().boot.screensaver_delay_items[
            ui().settings.screensaver_delay_index])
    {
        lv_obj_scroll_to_view(
            ui().boot.screensaver_delay_items[
                ui().settings.screensaver_delay_index],
            LV_ANIM_OFF);
    }
}

void chime_mode_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= CHIME_MODE_COUNT)
        return;
    ui().settings.chime.mode = (ChimeMode)selected;
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
}

void chime_sound_changed(
    const char *path, void *user_data)
{
    (void)user_data;
    if (!path)
        return;
    strlcpy(
        ui().chime_sound_path, path,
        sizeof(ui().chime_sound_path));
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
}

void chime_volume_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= kAudioVolumeLevelCount)
    {
        return;
    }
    ui().settings.chime.volume = (uint8_t)selected;
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
    ui().boot.chime_sound_selector.setPreviewVolume(
        audio_volume_from_index(ui().settings.chime.volume));
}

void chime_quiet_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ui().settings.chime.quiet_enabled = selected == 1;
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
}

void chime_quiet_start_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ui().settings.chime.quiet_start_hour = adjusted_hour(
        ui().settings.chime.quiet_start_hour, selected == 0 ? -1 : 1);
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
    update_chime_options_ui();
}

void chime_quiet_end_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ui().settings.chime.quiet_end_hour = adjusted_hour(
        ui().settings.chime.quiet_end_hour, selected == 0 ? -1 : 1);
    ui().app.settingsStore().saveChime(ui().settings.chime, ui().chime_sound_path);
    update_chime_options_ui();
}

void night_enabled_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ui().settings.night_mode.enabled = selected == 1;
    ui().app.settingsStore().saveNightMode(ui().settings.night_mode);
}

void night_screen_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ui().settings.night_mode.screen_off_enabled = selected == 1;
    ui().app.settingsStore().saveNightMode(ui().settings.night_mode);
}

void night_start_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ui().settings.night_mode.start_hour =
        adjusted_hour(ui().settings.night_mode.start_hour, selected == 0 ? -1 : 1);
    ui().app.settingsStore().saveNightMode(ui().settings.night_mode);
    update_night_options_ui();
}

void night_end_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ui().settings.night_mode.end_hour =
        adjusted_hour(ui().settings.night_mode.end_hour, selected == 0 ? -1 : 1);
    ui().app.settingsStore().saveNightMode(ui().settings.night_mode);
    update_night_options_ui();
}

void night_off_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected != 0 && selected != 2)
        return;
    ui().settings.night_mode.screen_off_hour =
        adjusted_hour(
            ui().settings.night_mode.screen_off_hour, selected == 0 ? -1 : 1);
    ui().app.settingsStore().saveNightMode(ui().settings.night_mode);
    update_night_options_ui();
}

void wifi_enabled_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(options);
    if (selected >= 2)
        return;
    ui().app.wifi().setEnabled(selected == 1);
    update_wifi_options_ui();
}

void boot_brightness_event(lv_event_t *event)
{
    lv_obj_t *options = (lv_obj_t *)lv_event_get_target(event);
    const uint32_t selected = lv_buttonmatrix_get_selected_button(options);
    if (selected <= static_cast<uint32_t>(BOOT_BRIGHTNESS_HIGHEST))
        apply_boot_brightness((BootBrightness)selected, true);
}
