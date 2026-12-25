#include "view_actions.h"

void BootOptionsView::init(lv_obj_t *screen)
{
    update_boot_translation_maps();

    ui().boot.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ui().boot.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ui().boot.panel, 292, 208);
    lv_obj_center(ui().boot.panel);
    lv_obj_set_style_bg_color(ui().boot.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ui().boot.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(ui().boot.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ui().boot.panel, 2, 0);
    lv_obj_set_style_radius(ui().boot.panel, 0, 0);
    lv_obj_set_style_pad_all(ui().boot.panel, 6, 0);

    ui().boot.title_bar =
        lv_obj_create(ui().boot.panel);
    lv_obj_remove_style_all(
        ui().boot.title_bar);
    lv_obj_remove_flag(
        ui().boot.title_bar,
        LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(
        ui().boot.title_bar, 276, 15);
    lv_obj_align(
        ui().boot.title_bar,
        LV_ALIGN_TOP_MID, 0, -3);

    for (uint8_t y = 1; y <= 11; y += 2)
    {
        lv_obj_t *stripe =
            lv_obj_create(ui().boot.title_bar);
        lv_obj_remove_style_all(stripe);
        lv_obj_remove_flag(
            stripe, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(stripe, lv_pct(100), 1);
        lv_obj_set_pos(stripe, 0, y);
        lv_obj_set_style_bg_color(
            stripe, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(
            stripe, LV_OPA_COVER, 0);
    }

    ui().boot.title_close =
        lv_obj_create(ui().boot.title_bar);
    lv_obj_remove_style_all(
        ui().boot.title_close);
    lv_obj_remove_flag(
        ui().boot.title_close,
        LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(
        ui().boot.title_close, 13, 11);
    lv_obj_set_pos(
        ui().boot.title_close, 6, 1);
    lv_obj_set_style_bg_color(
        ui().boot.title_close,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().boot.title_close,
        LV_OPA_COVER, 0);

    lv_obj_t *close_box =
        lv_obj_create(ui().boot.title_close);
    lv_obj_remove_flag(
        close_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(close_box, 11, 11);
    lv_obj_set_pos(close_box, 1, 0);
    lv_obj_set_style_bg_color(
        close_box, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        close_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(
        close_box,
        lv_color_black(), 0);
    lv_obj_set_style_border_width(
        close_box, 1, 0);
    lv_obj_set_style_radius(
        close_box, 0, 0);
    lv_obj_set_style_pad_all(
        close_box, 0, 0);

    ui().boot.title_zoom =
        lv_obj_create(ui().boot.title_bar);
    lv_obj_remove_style_all(
        ui().boot.title_zoom);
    lv_obj_remove_flag(
        ui().boot.title_zoom,
        LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(
        ui().boot.title_zoom, 13, 11);
    lv_obj_align(
        ui().boot.title_zoom,
        LV_ALIGN_TOP_RIGHT, -6, 1);
    lv_obj_set_style_bg_color(
        ui().boot.title_zoom,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().boot.title_zoom,
        LV_OPA_COVER, 0);

    lv_obj_t *zoom_box =
        lv_obj_create(ui().boot.title_zoom);
    lv_obj_remove_flag(
        zoom_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(zoom_box, 11, 11);
    lv_obj_set_pos(zoom_box, 1, 0);
    lv_obj_set_style_bg_color(
        zoom_box, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        zoom_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(
        zoom_box,
        lv_color_black(), 0);
    lv_obj_set_style_border_width(
        zoom_box, 1, 0);
    lv_obj_set_style_radius(
        zoom_box, 0, 0);
    lv_obj_set_style_pad_all(
        zoom_box, 0, 0);

    lv_obj_t *zoom_inset =
        lv_obj_create(ui().boot.title_zoom);
    lv_obj_remove_style_all(zoom_inset);
    lv_obj_remove_flag(
        zoom_inset, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(zoom_inset, 7, 7);
    lv_obj_set_pos(zoom_inset, 1, 0);
    lv_obj_set_style_border_color(
        zoom_inset, lv_color_black(), 0);
    lv_obj_set_style_border_width(
        zoom_inset, 1, 0);
    lv_obj_set_style_bg_opa(
        zoom_inset, LV_OPA_TRANSP, 0);

    lv_obj_t *title_separator =
        lv_obj_create(ui().boot.panel);
    lv_obj_remove_style_all(title_separator);
    lv_obj_remove_flag(
        title_separator, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(title_separator, 292, 1);
    lv_obj_align(
        title_separator, LV_ALIGN_TOP_MID, 0, 13);
    lv_obj_set_style_bg_color(
        title_separator, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(
        title_separator, LV_OPA_COVER, 0);

    ui().boot.title =
        lv_label_create(ui().boot.title_bar);
    lv_label_set_text(ui().boot.title, tr("Configuration"));
    lv_obj_set_style_text_font(
        ui().boot.title, &lv_font_chicago_8, 0);
    lv_obj_set_style_bg_color(
        ui().boot.title, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().boot.title, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_left(
        ui().boot.title, 5, 0);
    lv_obj_set_style_pad_right(
        ui().boot.title, 5, 0);
    lv_obj_set_style_pad_top(
        ui().boot.title, 1, 0);
    lv_obj_set_style_pad_bottom(
        ui().boot.title, 1, 0);
    lv_obj_align(
        ui().boot.title,
        LV_ALIGN_TOP_MID, 0, -2);
    lv_obj_move_foreground(
        ui().boot.title_close);
    lv_obj_move_foreground(
        ui().boot.title_zoom);
    lv_obj_move_foreground(
        ui().boot.title);

    for (size_t i = 0; i < BOOT_OPTIONS_PAGE_COUNT; ++i)
    {
        ui().boot.pages[i] =
            create_boot_options_page(ui().boot.panel);
    }

    lv_obj_t *home_page =
        ui().boot.pages[BOOT_OPTIONS_HOME];
    const char *section_names[BOOT_OPTIONS_SECTION_COUNT] = {
        tr("General"), tr("Display"), tr("Sound"), tr("System")};
    const lv_align_t section_alignments[BOOT_OPTIONS_SECTION_COUNT] = {
        LV_ALIGN_TOP_LEFT, LV_ALIGN_TOP_RIGHT,
        LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_RIGHT};
    const int16_t section_x[BOOT_OPTIONS_SECTION_COUNT] = {
        4, -4, 4, -4};
    for (uint8_t i = 0; i < BOOT_OPTIONS_SECTION_COUNT; ++i)
    {
        lv_obj_t *button =
            create_action_button(
                home_page, section_names[i],
                boot_options_section_event);
        ui().boot.section_labels[i] =
            lv_obj_get_child(button, 0);
        lv_obj_set_user_data(
            button, (void *)(uintptr_t)i);
        lv_obj_set_size(button, 130, 52);
        lv_obj_align(
            button, section_alignments[i],
            section_x[i], 0);
    }
    ui().boot.home_calibration_label =
        lv_label_create(home_page);
    lv_label_set_text(
        ui().boot.home_calibration_label,
        tr("Click again for calibration"));
    lv_obj_set_style_text_font(
        ui().boot.home_calibration_label,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_bg_color(
        ui().boot.home_calibration_label,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().boot.home_calibration_label,
        LV_OPA_COVER, 0);
    lv_obj_set_style_pad_left(
        ui().boot.home_calibration_label, 4, 0);
    lv_obj_set_style_pad_right(
        ui().boot.home_calibration_label, 4, 0);
    lv_obj_set_style_pad_top(
        ui().boot.home_calibration_label, 1, 0);
    lv_obj_set_style_pad_bottom(
        ui().boot.home_calibration_label, 1, 0);
    lv_obj_center(
        ui().boot.home_calibration_label);

    lv_obj_t *preferences_page =
        ui().boot.pages[BOOT_OPTIONS_PREFERENCES];
    ui().boot.brightness_label = lv_label_create(preferences_page);
    lv_label_set_text(ui().boot.brightness_label, tr("Brightness"));
    lv_obj_set_style_text_font(ui().boot.brightness_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.brightness_label, LV_ALIGN_TOP_MID, 0, 0);

    ui().boot.brightness_options =
        lv_buttonmatrix_create(preferences_page);
    lv_buttonmatrix_set_map(
        ui().boot.brightness_options, ui().brightness_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.brightness_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.brightness_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.brightness_options, true);
    lv_obj_set_size(
        ui().boot.brightness_options, 260, 48);
    lv_obj_align(
        ui().boot.brightness_options,
        LV_ALIGN_TOP_MID, 0, 13);
    style_boot_options_matrix(ui().boot.brightness_options);
    lv_obj_add_event_cb(
        ui().boot.brightness_options, boot_brightness_event,
                        LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *language_page =
        ui().boot.pages[BOOT_OPTIONS_LANGUAGE];
    ui().boot.language_options =
        lv_list_create(language_page);
    lv_obj_set_size(
        ui().boot.language_options, 260, 124);
    lv_obj_center(ui().boot.language_options);
    selector_list_style_container(
        ui().boot.language_options);
    for (uint32_t i = 0; i < UI_LANGUAGE_COUNT; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ui().boot.language_options, nullptr,
            localization_language_name((UiLanguage)i));
        ui().boot.language_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, language_event, LV_EVENT_CLICKED, nullptr);
    }

    lv_obj_t *regional_page =
        ui().boot.pages[BOOT_OPTIONS_REGIONAL];
    ui().boot.date_format_options =
        lv_buttonmatrix_create(regional_page);
    lv_buttonmatrix_set_map(
        ui().boot.date_format_options,
        ui().date_format_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.date_format_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.date_format_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.date_format_options, true);
    lv_obj_set_size(
        ui().boot.date_format_options, 260, 50);
    lv_obj_align(
        ui().boot.date_format_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.date_format_options);
    lv_obj_set_style_pad_column(
        ui().boot.date_format_options, 6, 0);
    lv_obj_add_event_cb(
        ui().boot.date_format_options,
        date_format_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.regional_hour_button =
        create_action_button(
            regional_page,
            ui().settings.time_format.hour_format == HourFormat::Hour12
                ? tr("12-hour")
                : tr("24-hour"),
            regional_hour_event);
    lv_obj_set_size(
        ui().boot.regional_hour_button, 126, 30);
    lv_obj_align(ui().boot.regional_hour_button,
        LV_ALIGN_TOP_LEFT, 0, 48);
    ui().boot.regional_hour_label =
        lv_obj_get_child(
            ui().boot.regional_hour_button, 0);

    ui().boot.regional_temperature_button =
        create_action_button(
            regional_page,
            ui().settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
                ? "°F"
                : "°C",
            regional_temperature_event);
    lv_obj_set_size(
        ui().boot.regional_temperature_button, 126, 30);
    lv_obj_align(ui().boot.regional_temperature_button,
        LV_ALIGN_TOP_RIGHT, 0, 48);
    ui().boot.regional_temperature_label =
        lv_obj_get_child(
            ui().boot.regional_temperature_button, 0);

    lv_obj_t *datetime_page =
        ui().boot.pages[BOOT_OPTIONS_DATETIME];
    ui().boot.datetime_fields =
        lv_buttonmatrix_create(datetime_page);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.datetime_fields,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.datetime_fields,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.datetime_fields, true);
    lv_obj_set_size(
        ui().boot.datetime_fields, 260, 76);
    lv_obj_align(
        ui().boot.datetime_fields,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.datetime_fields);
    lv_obj_set_style_pad_row(
        ui().boot.datetime_fields, 6, 0);
    lv_obj_set_style_pad_column(
        ui().boot.datetime_fields, 6, 0);
    lv_obj_add_event_cb(
        ui().boot.datetime_fields,
        boot_datetime_field_event,
        LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.datetime_minus =
        create_action_button(
            datetime_page, "-",
            boot_datetime_minus_event);
    lv_obj_set_size(
        ui().boot.datetime_minus, 126, 46);
    lv_obj_align(
        ui().boot.datetime_minus,
        LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_add_event_cb(
        ui().boot.datetime_minus,
        boot_datetime_minus_event,
        LV_EVENT_LONG_PRESSED_REPEAT, nullptr);

    ui().boot.datetime_plus =
        create_action_button(
            datetime_page, "+",
            boot_datetime_plus_event);
    lv_obj_set_size(
        ui().boot.datetime_plus, 126, 46);
    lv_obj_align(
        ui().boot.datetime_plus,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_event_cb(
        ui().boot.datetime_plus,
        boot_datetime_plus_event,
        LV_EVENT_LONG_PRESSED_REPEAT, nullptr);

    ui().boot.refreshDateTime();

    lv_obj_t *clock_face_page =
        ui().boot.pages[BOOT_OPTIONS_CLOCK_FACE];
    ui().boot.clock_face_options =
        lv_list_create(clock_face_page);
    lv_obj_set_size(
        ui().boot.clock_face_options, 260, 124);
    lv_obj_center(ui().boot.clock_face_options);
    selector_list_style_container(
        ui().boot.clock_face_options);

    lv_obj_t *face_settings_page =
        ui().boot.pages[BOOT_OPTIONS_FACE_SETTINGS];

    ui().boot.flip_speed_options = create_action_button(
        face_settings_page, tr("Animation: Normal"), flip_speed_event);
    lv_obj_set_size(ui().boot.flip_speed_options, 126, 58);
    lv_obj_align(ui().boot.flip_speed_options, LV_ALIGN_TOP_LEFT, 0, 0);
    ui().boot.flip_speed_label = lv_obj_get_child(
        ui().boot.flip_speed_options, 0);

    ui().boot.colon_blink_options = create_action_button(
        face_settings_page, tr("Blink: Yes"), colon_blink_event);
    lv_obj_set_size(ui().boot.colon_blink_options, 126, 58);
    lv_obj_align(ui().boot.colon_blink_options, LV_ALIGN_TOP_RIGHT, 0, 0);
    ui().boot.colon_blink_label = lv_obj_get_child(
        ui().boot.colon_blink_options, 0);

    ui().boot.continuous_seconds_options = create_action_button(
        face_settings_page, tr("Continuous: No"), continuous_seconds_event);
    lv_obj_set_size(ui().boot.continuous_seconds_options, 126, 58);
    lv_obj_align(ui().boot.continuous_seconds_options, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ui().boot.continuous_seconds_label = lv_obj_get_child(
        ui().boot.continuous_seconds_options, 0);

    ui().boot.regional_seconds_button = create_action_button(
        face_settings_page, tr("Show seconds: No"), regional_seconds_event);
    lv_obj_set_size(ui().boot.regional_seconds_button, 126, 58);
    lv_obj_align(ui().boot.regional_seconds_button, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    ui().boot.regional_seconds_label = lv_obj_get_child(
        ui().boot.regional_seconds_button, 0);

    // Translated settings can exceed one line. Keep the four touch targets
    // fixed and wrap within their existing borders.
    for (auto *label : {ui().boot.flip_speed_label, ui().boot.colon_blink_label,
                        ui().boot.continuous_seconds_label, ui().boot.regional_seconds_label})
    {
        lv_obj_set_width(label, 118);
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    }

    lv_obj_t *screensaver_page =
        ui().boot.pages[BOOT_OPTIONS_SCREENSAVER];
    ui().boot.screensaver_options =
        lv_list_create(screensaver_page);
    lv_obj_set_size(
        ui().boot.screensaver_options, 126, 124);
    lv_obj_align(
        ui().boot.screensaver_options,
        LV_ALIGN_LEFT_MID, 0, 0);
    selector_list_style_container(
        ui().boot.screensaver_options);
    for (uint8_t i = 0; i < SCREENSAVER_MODE_COUNT; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ui().boot.screensaver_options, nullptr,
            screensaver_mode_text(
                static_cast<ScreensaverMode>(i)));
        ui().boot.screensaver_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, screensaver_event, LV_EVENT_CLICKED, nullptr);
    }
    update_screensaver_mode_button(true);

    ui().boot.screensaver_delay_label =
        lv_label_create(screensaver_page);
    lv_label_set_text(
        ui().boot.screensaver_delay_label,
        tr("Start after"));
    lv_obj_set_style_text_font(
        ui().boot.screensaver_delay_label,
        &lv_font_chicago_8, 0);
    lv_obj_align(
        ui().boot.screensaver_delay_label,
        LV_ALIGN_TOP_RIGHT, -26, 0);

    ui().boot.screensaver_delay_options =
        lv_list_create(screensaver_page);
    lv_obj_set_size(
        ui().boot.screensaver_delay_options, 126, 105);
    lv_obj_align(
        ui().boot.screensaver_delay_options,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    selector_list_style_container(
        ui().boot.screensaver_delay_options);
    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ui().boot.screensaver_delay_options, nullptr,
            ui().screensaver_delay_map[i]);
        ui().boot.screensaver_delay_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, screensaver_delay_event,
            LV_EVENT_CLICKED, nullptr);
    }
    update_screensaver_delay_selection(true);

    lv_obj_t *night_schedule_page =
        ui().boot.pages[BOOT_OPTIONS_NIGHT_SCHEDULE];
    ui().boot.night_enabled_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ui().boot.night_enabled_options, ui().night_enabled_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_enabled_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_enabled_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.night_enabled_options, true);
    lv_obj_set_size(
        ui().boot.night_enabled_options, 260, 28);
    lv_obj_align(
        ui().boot.night_enabled_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.night_enabled_options);
    lv_obj_add_event_cb(
        ui().boot.night_enabled_options,
        night_enabled_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.dim_from_label = lv_label_create(night_schedule_page);
    lv_label_set_text(ui().boot.dim_from_label, tr("Dim from"));
    lv_obj_set_style_text_font(ui().boot.dim_from_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.dim_from_label, LV_ALIGN_TOP_MID, 0, 34);

    ui().boot.night_start_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ui().boot.night_start_options, ui().night_start_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_start_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ui().boot.night_start_options, 260, 28);
    lv_obj_align(
        ui().boot.night_start_options,
        LV_ALIGN_TOP_MID, 0, 50);
    style_boot_options_matrix(
        ui().boot.night_start_options);
    lv_obj_set_style_pad_column(
        ui().boot.night_start_options, 18, 0);
    lv_obj_add_event_cb(
        ui().boot.night_start_options,
        night_start_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.normal_at_label = lv_label_create(night_schedule_page);
    lv_label_set_text(ui().boot.normal_at_label, tr("Normal at"));
    lv_obj_set_style_text_font(ui().boot.normal_at_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.normal_at_label, LV_ALIGN_TOP_MID, 0, 84);

    ui().boot.night_end_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ui().boot.night_end_options, ui().night_end_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_end_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ui().boot.night_end_options, 260, 28);
    lv_obj_align(
        ui().boot.night_end_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.night_end_options);
    lv_obj_set_style_pad_column(
        ui().boot.night_end_options, 18, 0);
    lv_obj_add_event_cb(
        ui().boot.night_end_options,
        night_end_event, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *night_screen_page =
        ui().boot.pages[BOOT_OPTIONS_NIGHT_SCREEN];
    ui().boot.night_screen_options =
        lv_buttonmatrix_create(night_screen_page);
    lv_buttonmatrix_set_map(
        ui().boot.night_screen_options, ui().night_screen_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_screen_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_screen_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.night_screen_options, true);
    lv_obj_set_size(
        ui().boot.night_screen_options, 260, 52);
    lv_obj_align(
        ui().boot.night_screen_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.night_screen_options);
    lv_obj_add_event_cb(
        ui().boot.night_screen_options,
        night_screen_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.screen_off_label = lv_label_create(night_screen_page);
    lv_label_set_text(ui().boot.screen_off_label, tr("Screen off at"));
    lv_obj_set_style_text_font(ui().boot.screen_off_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.screen_off_label, LV_ALIGN_TOP_MID, 0, 59);

    ui().boot.night_off_options =
        lv_buttonmatrix_create(night_screen_page);
    lv_buttonmatrix_set_map(
        ui().boot.night_off_options, ui().night_off_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.night_off_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ui().boot.night_off_options, 260, 50);
    lv_obj_align(
        ui().boot.night_off_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.night_off_options);
    lv_obj_add_event_cb(
        ui().boot.night_off_options,
        night_off_event, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *chime_page =
        ui().boot.pages[BOOT_OPTIONS_CHIME];
    ui().boot.chime_mode_options =
        lv_buttonmatrix_create(chime_page);
    lv_buttonmatrix_set_map(
        ui().boot.chime_mode_options, ui().chime_mode_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_mode_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_mode_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.chime_mode_options, true);
    lv_obj_set_size(
        ui().boot.chime_mode_options, 260, 124);
    lv_obj_center(ui().boot.chime_mode_options);
    style_boot_options_matrix(
        ui().boot.chime_mode_options);
    lv_obj_add_event_cb(
        ui().boot.chime_mode_options,
        chime_mode_event, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *chime_sound_page =
        ui().boot.pages[BOOT_OPTIONS_CHIME_SOUND];
    ui().boot.chime_sound_selector.begin(
        chime_sound_page,
        ui().chime_sound_path,
        audio_volume_from_index(ui().settings.chime.volume),
        chime_sound_changed,
        nullptr);

    lv_obj_t *chime_volume_page =
        ui().boot.pages[BOOT_OPTIONS_CHIME_VOLUME];
    ui().boot.chime_volume_options =
        lv_buttonmatrix_create(chime_volume_page);
    lv_buttonmatrix_set_map(
        ui().boot.chime_volume_options, ui().chime_volume_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_volume_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_volume_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.chime_volume_options, true);
    lv_obj_set_size(
        ui().boot.chime_volume_options, 260, 124);
    lv_obj_center(ui().boot.chime_volume_options);
    style_boot_options_matrix(
        ui().boot.chime_volume_options);
    lv_obj_add_event_cb(
        ui().boot.chime_volume_options,
        chime_volume_event, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *chime_quiet_page =
        ui().boot.pages[BOOT_OPTIONS_CHIME_QUIET];
    ui().boot.chime_quiet_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_options, ui().chime_quiet_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_quiet_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_quiet_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.chime_quiet_options, true);
    lv_obj_set_size(
        ui().boot.chime_quiet_options, 260, 28);
    lv_obj_align(
        ui().boot.chime_quiet_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.chime_quiet_options);
    lv_obj_add_event_cb(
        ui().boot.chime_quiet_options,
        chime_quiet_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.quiet_from_label = lv_label_create(chime_quiet_page);
    lv_label_set_text(ui().boot.quiet_from_label, tr("Quiet from"));
    lv_obj_set_style_text_font(ui().boot.quiet_from_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.quiet_from_label, LV_ALIGN_TOP_MID, 0, 34);

    ui().boot.chime_quiet_start_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_start_options,
        ui().chime_quiet_start_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_quiet_start_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ui().boot.chime_quiet_start_options, 260, 28);
    lv_obj_align(
        ui().boot.chime_quiet_start_options,
        LV_ALIGN_TOP_MID, 0, 50);
    style_boot_options_matrix(
        ui().boot.chime_quiet_start_options);
    lv_obj_set_style_pad_column(
        ui().boot.chime_quiet_start_options, 18, 0);
    lv_obj_add_event_cb(
        ui().boot.chime_quiet_start_options,
        chime_quiet_start_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.quiet_end_label = lv_label_create(chime_quiet_page);
    lv_label_set_text(ui().boot.quiet_end_label, tr("Quiet ends"));
    lv_obj_set_style_text_font(ui().boot.quiet_end_label, &lv_font_chicago_8, 0);
    lv_obj_align(ui().boot.quiet_end_label, LV_ALIGN_TOP_MID, 0, 84);

    ui().boot.chime_quiet_end_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_end_options,
        ui().chime_quiet_end_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.chime_quiet_end_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ui().boot.chime_quiet_end_options, 260, 28);
    lv_obj_align(
        ui().boot.chime_quiet_end_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.chime_quiet_end_options);
    lv_obj_set_style_pad_column(
        ui().boot.chime_quiet_end_options, 18, 0);
    lv_obj_add_event_cb(
        ui().boot.chime_quiet_end_options,
        chime_quiet_end_event, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_t *wifi_page =
        ui().boot.pages[BOOT_OPTIONS_WIFI];
    ui().boot.wifi_enabled_options =
        lv_buttonmatrix_create(wifi_page);
    lv_buttonmatrix_set_map(
        ui().boot.wifi_enabled_options, ui().wifi_enabled_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.wifi_enabled_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ui().boot.wifi_enabled_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ui().boot.wifi_enabled_options, true);
    lv_obj_set_size(
        ui().boot.wifi_enabled_options, 260, 36);
    lv_obj_align(
        ui().boot.wifi_enabled_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ui().boot.wifi_enabled_options);
    lv_obj_add_event_cb(
        ui().boot.wifi_enabled_options,
        wifi_enabled_event, LV_EVENT_VALUE_CHANGED, nullptr);

    ui().boot.wifi_status = lv_label_create(wifi_page);
    lv_label_set_text(
        ui().boot.wifi_status,
        tr("Wi-Fi disabled\nClock remains fully offline"));
    lv_obj_set_width(ui().boot.wifi_status, 260);
    lv_obj_set_style_text_font(
        ui().boot.wifi_status, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ui().boot.wifi_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        ui().boot.wifi_status,
        LV_ALIGN_TOP_MID, 0, 45);

    lv_obj_t *wifi_setup_button =
        create_action_button(
            wifi_page, tr("Setup Wi-Fi"), boot_wifi_setup_event);
    ui().boot.wifi_setup_label =
        lv_obj_get_child(wifi_setup_button, 0);
    lv_obj_set_size(wifi_setup_button, 130, 46);
    lv_obj_align(wifi_setup_button, LV_ALIGN_BOTTOM_MID, -67, 0);
    if (!maclock_hal().isLocal())
    {
        auto *access = create_action_button(wifi_page, tr("Web: 5 min"), [](lv_event_t *) {
            ui().app.controlPanel().toggleMaintenance();
            update_wifi_options_ui();
        });
        ui().boot.maintenance_label = lv_obj_get_child(access, 0);
        lv_obj_set_size(access, 126, 46);
        lv_obj_align(access, LV_ALIGN_BOTTOM_MID, 67, 0);
    }
    else
    {
        lv_obj_set_size(wifi_setup_button, 260, 46);
        lv_obj_align(wifi_setup_button, LV_ALIGN_BOTTOM_MID, 0, 0);
    }

    lv_obj_t *start_page =
        ui().boot.pages[BOOT_OPTIONS_START];
    lv_obj_t *clock_button =
        create_action_button(start_page, tr("Clock"),
                             boot_start_clock_event);
    ui().boot.clock_button_label =
        lv_obj_get_child(clock_button, 0);
    lv_label_set_text(
        ui().boot.clock_button_label, tr("Clock"));
    lv_obj_set_size(clock_button, 122, 82);
    lv_obj_align(clock_button, LV_ALIGN_TOP_LEFT, 8, 0);

    lv_obj_t *emulator_button =
        create_action_button(start_page, tr("Emulator\nNo alarms"),
                             boot_start_emulator_event);
    ui().boot.emulator_button_label =
        lv_obj_get_child(emulator_button, 0);
    lv_obj_set_style_text_align(
        ui().boot.emulator_button_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(emulator_button, 122, 82);
    lv_obj_align(emulator_button, LV_ALIGN_TOP_RIGHT, -8, 0);

    lv_obj_t *boot_mode_button =
        create_action_button(
            start_page, "", boot_mode_toggle_event);
    ui().boot.boot_mode_button_label =
        lv_obj_get_child(boot_mode_button, 0);
    lv_obj_set_size(boot_mode_button, 260, 38);
    lv_obj_align(boot_mode_button, LV_ALIGN_BOTTOM_MID, 0, 0);
    update_boot_mode_button();

    lv_obj_t *tools_page =
        ui().boot.pages[BOOT_OPTIONS_TOOLS];
    lv_obj_t *diagnostics_button =
        create_action_button(tools_page, tr("Diagnostics"),
                             boot_diagnostics_event);
    ui().boot.diagnostics_button_label =
        lv_obj_get_child(diagnostics_button, 0);
    lv_obj_set_size(diagnostics_button, 260, 58);
    lv_obj_align(diagnostics_button, LV_ALIGN_TOP_MID, 0, 0);

    ui().boot.rtc_status = lv_label_create(tools_page);
    lv_label_set_text(ui().boot.rtc_status, tr("RTC: checking..."));
    lv_obj_set_width(ui().boot.rtc_status, 260);
    lv_obj_set_style_text_font(ui().boot.rtc_status,
                               &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(ui().boot.rtc_status,
                                LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        ui().boot.rtc_status, LV_ALIGN_TOP_MID, 0, 72);

    lv_obj_t *calibration_label = lv_label_create(tools_page);
    ui().boot.calibration_label = calibration_label;
    lv_label_set_text(
        calibration_label, tr("Press Clock for screen calibration"));
    lv_obj_set_style_text_font(calibration_label, &lv_font_chicago_8, 0);
    lv_obj_align(calibration_label, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t *update_page =
        ui().boot.pages[BOOT_OPTIONS_UPDATE];
    ui().boot.update_status =
        lv_label_create(update_page);
    lv_label_set_text(
        ui().boot.update_status,
        tr("Checking for updates..."));
    lv_label_set_long_mode(
        ui().boot.update_status,
        LV_LABEL_LONG_DOT);
    lv_obj_set_size(
        ui().boot.update_status, 260, 56);
    lv_obj_set_style_text_font(
        ui().boot.update_status,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ui().boot.update_status,
        LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(
        ui().boot.update_status, 3, 0);
    lv_obj_align(
        ui().boot.update_status,
        LV_ALIGN_TOP_MID, 0, 4);

    ui().boot.update_progress =
        lv_bar_create(update_page);
    lv_bar_set_range(
        ui().boot.update_progress, 0, 100);
    lv_bar_set_value(
        ui().boot.update_progress, 0, LV_ANIM_OFF);
    lv_obj_set_size(
        ui().boot.update_progress, 220, 14);
    lv_obj_align(
        ui().boot.update_progress,
        LV_ALIGN_TOP_MID, 0, 62);
    lv_obj_set_style_bg_color(
        ui().boot.update_progress,
        lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(
        ui().boot.update_progress,
        LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(
        ui().boot.update_progress,
        lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(
        ui().boot.update_progress,
        1, LV_PART_MAIN);
    lv_obj_set_style_radius(
        ui().boot.update_progress,
        0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(
        ui().boot.update_progress,
        2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(
        ui().boot.update_progress,
        lv_color_black(), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(
        ui().boot.update_progress,
        LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(
        ui().boot.update_progress,
        0, LV_PART_INDICATOR);
    lv_obj_add_flag(
        ui().boot.update_progress,
        LV_OBJ_FLAG_HIDDEN);

    ui().boot.update_refresh_assets =
        create_action_button(
            update_page, tr("Refresh Assets"),
            boot_update_refresh_assets_event);
    ui().boot.update_refresh_assets_label =
        lv_obj_get_child(
            ui().boot.update_refresh_assets, 0);
    lv_obj_set_size(
        ui().boot.update_refresh_assets, 164, 26);
    lv_obj_align(
        ui().boot.update_refresh_assets,
        LV_ALIGN_TOP_MID, 0, 56);

    ui().boot.update_primary =
        create_action_button(
            update_page, tr("Check Now"),
            boot_update_primary_event);
    ui().boot.update_primary_label =
        lv_obj_get_child(
            ui().boot.update_primary, 0);
    lv_obj_set_size(
        ui().boot.update_primary, 84, 40);
    lv_obj_align(
        ui().boot.update_primary,
        LV_ALIGN_BOTTOM_MID, 0, 0);

    ui().boot.update_later =
        create_action_button(
            update_page, tr("Later"),
            boot_update_later_event);
    ui().boot.update_later_label =
        lv_obj_get_child(
            ui().boot.update_later, 0);
    lv_obj_set_size(
        ui().boot.update_later, 84, 40);
    lv_obj_align(
        ui().boot.update_later,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(
        ui().boot.update_later,
        LV_OBJ_FLAG_HIDDEN);

    ui().boot.update_ignore =
        create_action_button(
            update_page, tr("Ignore"),
            boot_update_ignore_event);
    ui().boot.update_ignore_label =
        lv_obj_get_child(
            ui().boot.update_ignore, 0);
    lv_obj_set_size(
        ui().boot.update_ignore, 84, 40);
    lv_obj_align(
        ui().boot.update_ignore,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_flag(
        ui().boot.update_ignore,
        LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *about_page =
        ui().boot.pages[BOOT_OPTIONS_ABOUT];

    ui().boot.about_author =
        lv_label_create(about_page);
    lv_label_set_text(
        ui().boot.about_author,
        tr("Author: fensoft"));
    lv_obj_set_style_text_font(
        ui().boot.about_author,
        &lv_font_chicago_8, 0);
    lv_obj_align(
        ui().boot.about_author,
        LV_ALIGN_TOP_LEFT, 0, 0);

    ui().boot.about_link =
        lv_label_create(about_page);
    lv_label_set_text(
        ui().boot.about_link,
        "github.com/fensoft/\nmaclock");
    lv_obj_set_style_text_font(
        ui().boot.about_link,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_text_line_space(
        ui().boot.about_link, 2, 0);
    lv_obj_align(
        ui().boot.about_link,
        LV_ALIGN_TOP_LEFT, 0, 18);

    ui().boot.about_logo =
        lv_image_create(about_page);
    lv_image_set_src(
        ui().boot.about_logo, &fensoft_logo);
    lv_obj_set_size(
        ui().boot.about_logo, 64, 64);
    lv_image_set_inner_align(
        ui().boot.about_logo, LV_IMAGE_ALIGN_CONTAIN);
    lv_obj_align(
        ui().boot.about_logo,
        LV_ALIGN_TOP_LEFT, 4, 56);

    ui().boot.about_qr =
        lv_qrcode_create(about_page);
    lv_qrcode_set_size(
        ui().boot.about_qr, 112);
    lv_qrcode_set_dark_color(
        ui().boot.about_qr, lv_color_black());
    lv_qrcode_set_light_color(
        ui().boot.about_qr, lv_color_white());
    lv_qrcode_set_quiet_zone(
        ui().boot.about_qr, true);
    lv_qrcode_set_data(
        ui().boot.about_qr,
        "https://github.com/fensoft/maclock");
    lv_obj_align(
        ui().boot.about_qr,
        LV_ALIGN_RIGHT_MID, 0, 0);

    ui().boot.previous =
        create_action_button(
            ui().boot.panel, tr("Previous"),
            boot_options_previous_event);
    lv_obj_set_size(ui().boot.previous, 84, 40);
    lv_obj_align(
        ui().boot.previous,
        LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ui().boot.previous_label =
        lv_obj_get_child(ui().boot.previous, 0);

    ui().boot.exit =
        create_action_button(
            ui().boot.panel, tr("Exit"),
            boot_exit_event);
    lv_obj_set_size(ui().boot.exit, 84, 40);
    lv_obj_align(
        ui().boot.exit,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    ui().boot.exit_label =
        lv_obj_get_child(ui().boot.exit, 0);

    ui().boot.next =
        create_action_button(
            ui().boot.panel, tr("Next"),
            boot_options_next_event);
    lv_obj_set_size(ui().boot.next, 84, 40);
    lv_obj_align(
        ui().boot.next,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    ui().boot.next_label =
        lv_obj_get_child(ui().boot.next, 0);

    lv_obj_add_flag(ui().boot.panel, LV_OBJ_FLAG_HIDDEN);
    ui().boot.setPage(BOOT_OPTIONS_HOME);
}

void BootOptionsView::show()
{
    lv_buttonmatrix_clear_button_ctrl_all(ui().boot.brightness_options,
                                          LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_button_ctrl(ui().boot.brightness_options,
                                    (uint32_t)ui().settings.boot_brightness,
                                    LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_selected_button(
        ui().boot.brightness_options,
        (uint32_t)ui().settings.boot_brightness);

    update_boot_mode_button();
    update_regional_options_ui();
    update_face_customization_options_ui();
    update_clock_face_selection(true);
    update_screensaver_mode_button(true);
    update_screensaver_delay_selection(true);
    update_language_selection(true);
    update_night_options_ui();
    update_chime_options_ui();
    update_wifi_options_ui();
    ui().boot.refreshUpdate();
    ui().boot.setPage(
        ui().boot.page_on_show);
    ui().boot.page_on_show =
        BOOT_OPTIONS_HOME;

    char rtc_status[64];
    if (format_rtc_health(rtc_status, sizeof(rtc_status)))
    {
        lv_obj_add_flag(ui().boot.rtc_status, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_label_set_text(ui().boot.rtc_status, rtc_status);
        lv_obj_clear_flag(ui().boot.rtc_status, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(ui().boot.panel, LV_OBJ_FLAG_HIDDEN);
}
