#include "view_actions.h"

void BootOptionsView::init(lv_obj_t *screen)
{
    update_boot_translation_maps(ctx);

    ctx.boot.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ctx.boot.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ctx.boot.panel, 292, 208);
    lv_obj_center(ctx.boot.panel);
    lv_obj_set_style_bg_color(ctx.boot.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ctx.boot.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(ctx.boot.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ctx.boot.panel, 2, 0);
    lv_obj_set_style_radius(ctx.boot.panel, 0, 0);
    lv_obj_set_style_pad_all(ctx.boot.panel, 6, 0);

    ctx.boot.title_bar =
        lv_obj_create(ctx.boot.panel);
    lv_obj_remove_style_all(
        ctx.boot.title_bar);
    lv_obj_remove_flag(
        ctx.boot.title_bar,
        LV_OBJ_FLAG_SCROLLABLE);
    // Leave 1 px of white space inside the panel's 2 px border.
    lv_obj_set_size(
        ctx.boot.title_bar, 286, 15);
    lv_obj_align(
        ctx.boot.title_bar,
        LV_ALIGN_TOP_MID, 0, -3);

    for (uint8_t y = 1; y <= 11; y += 2)
    {
        lv_obj_t *stripe =
            lv_obj_create(ctx.boot.title_bar);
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

    ctx.boot.title_close =
        lv_obj_create(ctx.boot.title_bar);
    lv_obj_remove_style_all(
        ctx.boot.title_close);
    lv_obj_remove_flag(
        ctx.boot.title_close,
        LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(
        ctx.boot.title_close, 13, 11);
    lv_obj_set_pos(
        ctx.boot.title_close, 11, 1);
    lv_obj_set_style_bg_color(
        ctx.boot.title_close,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.boot.title_close,
        LV_OPA_COVER, 0);

    lv_obj_t *close_box =
        lv_obj_create(ctx.boot.title_close);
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

    ctx.boot.title_zoom =
        lv_obj_create(ctx.boot.title_bar);
    lv_obj_remove_style_all(
        ctx.boot.title_zoom);
    lv_obj_remove_flag(
        ctx.boot.title_zoom,
        LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(
        ctx.boot.title_zoom, 13, 11);
    lv_obj_align(
        ctx.boot.title_zoom,
        LV_ALIGN_TOP_RIGHT, -11, 1);
    lv_obj_set_style_bg_color(
        ctx.boot.title_zoom,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.boot.title_zoom,
        LV_OPA_COVER, 0);

    lv_obj_t *zoom_box =
        lv_obj_create(ctx.boot.title_zoom);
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
        lv_obj_create(ctx.boot.title_zoom);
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
        lv_obj_create(ctx.boot.panel);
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

    ctx.boot.title =
        lv_label_create(ctx.boot.title_bar);
    lv_label_set_text(ctx.boot.title, tr("Configuration"));
    lv_obj_set_style_text_font(
        ctx.boot.title, &lv_font_chicago_8, 0);
    lv_obj_set_style_bg_color(
        ctx.boot.title, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.boot.title, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_left(
        ctx.boot.title, 5, 0);
    lv_obj_set_style_pad_right(
        ctx.boot.title, 5, 0);
    lv_obj_set_style_pad_top(
        ctx.boot.title, 1, 0);
    lv_obj_set_style_pad_bottom(
        ctx.boot.title, 1, 0);
    lv_obj_align(
        ctx.boot.title,
        LV_ALIGN_TOP_MID, 0, -2);
    lv_obj_move_foreground(
        ctx.boot.title_close);
    lv_obj_move_foreground(
        ctx.boot.title_zoom);
    lv_obj_move_foreground(
        ctx.boot.title);

    for (size_t i = 0; i < BOOT_OPTIONS_PAGE_COUNT; ++i)
    {
        ctx.boot.pages[i] =
            create_boot_options_page(ctx.boot.panel);
    }

    lv_obj_t *home_page =
        ctx.boot.pages[BOOT_OPTIONS_HOME];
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
            create_action_button(ctx,
                home_page, section_names[i],
                boot_options_section_event);
        ctx.boot.section_labels[i] =
            lv_obj_get_child(button, 0);
        lv_obj_set_user_data(
            button, (void *)(uintptr_t)i);
        lv_obj_set_size(button, 130, 52);
        lv_obj_align(
            button, section_alignments[i],
            section_x[i], 0);
    }
    ctx.boot.home_calibration_label =
        lv_label_create(home_page);
    lv_label_set_text(
        ctx.boot.home_calibration_label,
        tr("Click again for calibration"));
    lv_obj_set_style_text_font(
        ctx.boot.home_calibration_label,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_bg_color(
        ctx.boot.home_calibration_label,
        lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.boot.home_calibration_label,
        LV_OPA_COVER, 0);
    lv_obj_set_style_pad_left(
        ctx.boot.home_calibration_label, 4, 0);
    lv_obj_set_style_pad_right(
        ctx.boot.home_calibration_label, 4, 0);
    lv_obj_set_style_pad_top(
        ctx.boot.home_calibration_label, 1, 0);
    lv_obj_set_style_pad_bottom(
        ctx.boot.home_calibration_label, 1, 0);
    lv_obj_center(
        ctx.boot.home_calibration_label);

    lv_obj_t *preferences_page =
        ctx.boot.pages[BOOT_OPTIONS_PREFERENCES];
    lv_obj_set_flex_flow(preferences_page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(preferences_page, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(preferences_page, 10, 0);

    ctx.boot.brightness_label = lv_label_create(preferences_page);
    lv_label_set_text(ctx.boot.brightness_label, tr("Brightness"));
    lv_obj_set_style_text_font(ctx.boot.brightness_label, &lv_font_chicago_8, 0);

    ctx.boot.brightness_options =
        lv_buttonmatrix_create(preferences_page);
    lv_buttonmatrix_set_map(
        ctx.boot.brightness_options, ctx.brightness_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.brightness_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.brightness_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.brightness_options, true);
    lv_obj_set_size(
        ctx.boot.brightness_options, 260, 48);
    style_boot_options_matrix(ctx.boot.brightness_options);
    lv_obj_add_event_cb(
        ctx.boot.brightness_options, boot_brightness_event,
                        LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *language_page =
        ctx.boot.pages[BOOT_OPTIONS_LANGUAGE];
    ctx.boot.language_options =
        lv_list_create(language_page);
    lv_obj_set_size(
        ctx.boot.language_options, 260, 124);
    lv_obj_center(ctx.boot.language_options);
    selector_list_style_container(
        ctx.boot.language_options);
    for (uint32_t i = 0; i < UI_LANGUAGE_COUNT; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ctx.boot.language_options, nullptr,
            localization_language_name((UiLanguage)i));
        ctx.boot.language_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, language_event, LV_EVENT_CLICKED, &ctx);
    }

    lv_obj_t *regional_page =
        ctx.boot.pages[BOOT_OPTIONS_REGIONAL];
    constexpr int regional_row_height = 50;
    constexpr int regional_second_row_y = regional_row_height + 10;
    ctx.boot.date_format_options =
        lv_buttonmatrix_create(regional_page);
    lv_buttonmatrix_set_map(
        ctx.boot.date_format_options,
        ctx.date_format_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.date_format_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.date_format_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.date_format_options, true);
    lv_obj_set_size(
        ctx.boot.date_format_options, 260, regional_row_height);
    lv_obj_align(
        ctx.boot.date_format_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.date_format_options);
    lv_obj_set_style_pad_column(
        ctx.boot.date_format_options, 6, 0);
    lv_obj_add_event_cb(
        ctx.boot.date_format_options,
        date_format_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.regional_hour_button =
        create_action_button(ctx,
            regional_page,
            ctx.settings.time_format.hour_format == HourFormat::Hour12
                ? tr("12-hour")
                : tr("24-hour"),
            regional_hour_event);
    lv_obj_set_size(
        ctx.boot.regional_hour_button, 126, regional_row_height);
    lv_obj_align(ctx.boot.regional_hour_button,
        LV_ALIGN_TOP_LEFT, 8, regional_second_row_y);
    ctx.boot.regional_hour_label =
        lv_obj_get_child(
            ctx.boot.regional_hour_button, 0);

    ctx.boot.regional_temperature_button =
        create_action_button(ctx,
            regional_page,
            ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
                ? "°F"
                : "°C",
            regional_temperature_event);
    lv_obj_set_size(
        ctx.boot.regional_temperature_button, 126, regional_row_height);
    lv_obj_align(ctx.boot.regional_temperature_button,
        LV_ALIGN_TOP_RIGHT, -8, regional_second_row_y);
    ctx.boot.regional_temperature_label =
        lv_obj_get_child(
            ctx.boot.regional_temperature_button, 0);

    lv_obj_t *datetime_page =
        ctx.boot.pages[BOOT_OPTIONS_DATETIME];
    ctx.boot.datetime_fields =
        lv_buttonmatrix_create(datetime_page);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.datetime_fields,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.datetime_fields,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.datetime_fields, true);
    lv_obj_set_size(
        ctx.boot.datetime_fields, 260, 76);
    lv_obj_align(
        ctx.boot.datetime_fields,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.datetime_fields);
    lv_obj_set_style_pad_row(
        ctx.boot.datetime_fields, 6, 0);
    lv_obj_set_style_pad_column(
        ctx.boot.datetime_fields, 6, 0);
    lv_obj_add_event_cb(
        ctx.boot.datetime_fields,
        boot_datetime_field_event,
        LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.datetime_minus =
        create_action_button(ctx,
            datetime_page, "-",
            boot_datetime_minus_event);
    lv_obj_set_size(
        ctx.boot.datetime_minus, 126, 46);
    lv_obj_align(
        ctx.boot.datetime_minus,
        LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_add_event_cb(
        ctx.boot.datetime_minus,
        boot_datetime_minus_event,
        LV_EVENT_LONG_PRESSED_REPEAT, &ctx);

    ctx.boot.datetime_plus =
        create_action_button(ctx,
            datetime_page, "+",
            boot_datetime_plus_event);
    lv_obj_set_size(
        ctx.boot.datetime_plus, 126, 46);
    lv_obj_align(
        ctx.boot.datetime_plus,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_event_cb(
        ctx.boot.datetime_plus,
        boot_datetime_plus_event,
        LV_EVENT_LONG_PRESSED_REPEAT, &ctx);

    ctx.boot.refreshDateTime();

    lv_obj_t *clock_face_page =
        ctx.boot.pages[BOOT_OPTIONS_CLOCK_FACE];
    ctx.boot.clock_face_options =
        lv_list_create(clock_face_page);
    lv_obj_set_size(
        ctx.boot.clock_face_options, 260, 124);
    lv_obj_center(ctx.boot.clock_face_options);
    selector_list_style_container(
        ctx.boot.clock_face_options);

    lv_obj_t *face_settings_page =
        ctx.boot.pages[BOOT_OPTIONS_FACE_SETTINGS];

    ctx.boot.flip_speed_options = create_action_button(ctx,
        face_settings_page, tr("Animation: Normal"), flip_speed_event);
    lv_obj_set_size(ctx.boot.flip_speed_options, 126, 58);
    lv_obj_align(ctx.boot.flip_speed_options, LV_ALIGN_TOP_LEFT, 0, 0);
    ctx.boot.flip_speed_label = lv_obj_get_child(
        ctx.boot.flip_speed_options, 0);

    ctx.boot.colon_blink_options = create_action_button(ctx,
        face_settings_page, tr("Blink: Yes"), colon_blink_event);
    lv_obj_set_size(ctx.boot.colon_blink_options, 126, 58);
    lv_obj_align(ctx.boot.colon_blink_options, LV_ALIGN_TOP_RIGHT, 0, 0);
    ctx.boot.colon_blink_label = lv_obj_get_child(
        ctx.boot.colon_blink_options, 0);

    ctx.boot.continuous_seconds_options = create_action_button(ctx,
        face_settings_page, tr("Continuous: No"), continuous_seconds_event);
    lv_obj_set_size(ctx.boot.continuous_seconds_options, 126, 58);
    lv_obj_align(ctx.boot.continuous_seconds_options, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ctx.boot.continuous_seconds_label = lv_obj_get_child(
        ctx.boot.continuous_seconds_options, 0);

    ctx.boot.regional_seconds_button = create_action_button(ctx,
        face_settings_page, tr("Show seconds: No"), regional_seconds_event);
    lv_obj_set_size(ctx.boot.regional_seconds_button, 126, 58);
    lv_obj_align(ctx.boot.regional_seconds_button, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    ctx.boot.regional_seconds_label = lv_obj_get_child(
        ctx.boot.regional_seconds_button, 0);

    // Translated settings can exceed one line. Keep the four touch targets
    // fixed and wrap within their existing borders.
    for (auto *label : {ctx.boot.flip_speed_label, ctx.boot.colon_blink_label,
                        ctx.boot.continuous_seconds_label, ctx.boot.regional_seconds_label})
    {
        lv_obj_set_width(label, 118);
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    }

    lv_obj_t *screensaver_page =
        ctx.boot.pages[BOOT_OPTIONS_SCREENSAVER];
    ctx.boot.screensaver_options =
        lv_list_create(screensaver_page);
    lv_obj_set_size(
        ctx.boot.screensaver_options, 126, 124);
    lv_obj_align(
        ctx.boot.screensaver_options,
        LV_ALIGN_LEFT_MID, 0, 0);
    selector_list_style_container(
        ctx.boot.screensaver_options);
    for (uint8_t i = 0; i < SCREENSAVER_MODE_COUNT; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ctx.boot.screensaver_options, nullptr,
            screensaver_mode_text(
                static_cast<ScreensaverMode>(i)));
        ctx.boot.screensaver_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, screensaver_event, LV_EVENT_CLICKED, &ctx);
    }
    update_screensaver_mode_button(ctx, true);

    ctx.boot.screensaver_delay_label =
        lv_label_create(screensaver_page);
    lv_label_set_text(
        ctx.boot.screensaver_delay_label,
        tr("Start after"));
    lv_obj_set_style_text_font(
        ctx.boot.screensaver_delay_label,
        &lv_font_chicago_8, 0);
    lv_obj_align(
        ctx.boot.screensaver_delay_label,
        LV_ALIGN_TOP_RIGHT, -26, 0);

    ctx.boot.screensaver_delay_options =
        lv_list_create(screensaver_page);
    lv_obj_set_size(
        ctx.boot.screensaver_delay_options, 126, 105);
    lv_obj_align(
        ctx.boot.screensaver_delay_options,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    selector_list_style_container(
        ctx.boot.screensaver_delay_options);
    for (uint32_t i = 0; i < kScreensaverDelayCount; ++i)
    {
        lv_obj_t *item = lv_list_add_button(
            ctx.boot.screensaver_delay_options, nullptr,
            ctx.screensaver_delay_map[i]);
        ctx.boot.screensaver_delay_items[i] = item;
        selector_list_style_item(item);
        lv_obj_set_user_data(item, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(
            item, screensaver_delay_event,
            LV_EVENT_CLICKED, &ctx);
    }
    update_screensaver_delay_selection(ctx, true);

    lv_obj_t *night_schedule_page =
        ctx.boot.pages[BOOT_OPTIONS_NIGHT_SCHEDULE];
    ctx.boot.night_enabled_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ctx.boot.night_enabled_options, ctx.night_enabled_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_enabled_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_enabled_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.night_enabled_options, true);
    lv_obj_set_size(
        ctx.boot.night_enabled_options, 260, 28);
    lv_obj_align(
        ctx.boot.night_enabled_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.night_enabled_options);
    lv_obj_add_event_cb(
        ctx.boot.night_enabled_options,
        night_enabled_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.dim_from_label = lv_label_create(night_schedule_page);
    lv_label_set_text(ctx.boot.dim_from_label, tr("Dim from"));
    lv_obj_set_style_text_font(ctx.boot.dim_from_label, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.boot.dim_from_label, LV_ALIGN_TOP_MID, 0, 34);

    ctx.boot.night_start_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ctx.boot.night_start_options, ctx.night_start_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_start_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ctx.boot.night_start_options, 260, 28);
    lv_obj_align(
        ctx.boot.night_start_options,
        LV_ALIGN_TOP_MID, 0, 50);
    style_boot_options_matrix(
        ctx.boot.night_start_options);
    lv_obj_set_style_pad_column(
        ctx.boot.night_start_options, 18, 0);
    lv_obj_add_event_cb(
        ctx.boot.night_start_options,
        night_start_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.normal_at_label = lv_label_create(night_schedule_page);
    lv_label_set_text(ctx.boot.normal_at_label, tr("Normal at"));
    lv_obj_set_style_text_font(ctx.boot.normal_at_label, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.boot.normal_at_label, LV_ALIGN_TOP_MID, 0, 84);

    ctx.boot.night_end_options =
        lv_buttonmatrix_create(night_schedule_page);
    lv_buttonmatrix_set_map(
        ctx.boot.night_end_options, ctx.night_end_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_end_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ctx.boot.night_end_options, 260, 28);
    lv_obj_align(
        ctx.boot.night_end_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.night_end_options);
    lv_obj_set_style_pad_column(
        ctx.boot.night_end_options, 18, 0);
    lv_obj_add_event_cb(
        ctx.boot.night_end_options,
        night_end_event, LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *night_screen_page =
        ctx.boot.pages[BOOT_OPTIONS_NIGHT_SCREEN];
    ctx.boot.night_screen_options =
        lv_buttonmatrix_create(night_screen_page);
    lv_buttonmatrix_set_map(
        ctx.boot.night_screen_options, ctx.night_screen_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_screen_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_screen_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.night_screen_options, true);
    lv_obj_set_size(
        ctx.boot.night_screen_options, 260, 52);
    lv_obj_align(
        ctx.boot.night_screen_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.night_screen_options);
    lv_obj_add_event_cb(
        ctx.boot.night_screen_options,
        night_screen_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.screen_off_label = lv_label_create(night_screen_page);
    lv_label_set_text(ctx.boot.screen_off_label, tr("Screen off at"));
    lv_obj_set_style_text_font(ctx.boot.screen_off_label, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.boot.screen_off_label, LV_ALIGN_TOP_MID, 0, 59);

    ctx.boot.night_off_options =
        lv_buttonmatrix_create(night_screen_page);
    lv_buttonmatrix_set_map(
        ctx.boot.night_off_options, ctx.night_off_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.night_off_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ctx.boot.night_off_options, 260, 50);
    lv_obj_align(
        ctx.boot.night_off_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.night_off_options);
    lv_obj_add_event_cb(
        ctx.boot.night_off_options,
        night_off_event, LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *chime_page =
        ctx.boot.pages[BOOT_OPTIONS_CHIME];
    ctx.boot.chime_mode_options =
        lv_buttonmatrix_create(chime_page);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_mode_options, ctx.chime_mode_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_mode_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_mode_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.chime_mode_options, true);
    lv_obj_set_size(
        ctx.boot.chime_mode_options, 260, 124);
    lv_obj_center(ctx.boot.chime_mode_options);
    style_boot_options_matrix(
        ctx.boot.chime_mode_options);
    lv_obj_add_event_cb(
        ctx.boot.chime_mode_options,
        chime_mode_event, LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *chime_sound_page =
        ctx.boot.pages[BOOT_OPTIONS_CHIME_SOUND];
    ctx.boot.chime_sound_selector.begin(
        chime_sound_page,
        ctx.chime_sound_path,
        audio_volume_from_index(ctx.settings.chime.volume),
        ctx.app, chime_sound_changed,
        &ctx);

    lv_obj_t *chime_volume_page =
        ctx.boot.pages[BOOT_OPTIONS_CHIME_VOLUME];
    ctx.boot.chime_volume_options =
        lv_buttonmatrix_create(chime_volume_page);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_volume_options, ctx.chime_volume_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_volume_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_volume_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.chime_volume_options, true);
    lv_obj_set_size(
        ctx.boot.chime_volume_options, 260, 124);
    lv_obj_center(ctx.boot.chime_volume_options);
    style_boot_options_matrix(
        ctx.boot.chime_volume_options);
    lv_obj_add_event_cb(
        ctx.boot.chime_volume_options,
        chime_volume_event, LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *chime_quiet_page =
        ctx.boot.pages[BOOT_OPTIONS_CHIME_QUIET];
    ctx.boot.chime_quiet_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_options, ctx.chime_quiet_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_quiet_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_quiet_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.chime_quiet_options, true);
    lv_obj_set_size(
        ctx.boot.chime_quiet_options, 260, 28);
    lv_obj_align(
        ctx.boot.chime_quiet_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.chime_quiet_options);
    lv_obj_add_event_cb(
        ctx.boot.chime_quiet_options,
        chime_quiet_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.quiet_from_label = lv_label_create(chime_quiet_page);
    lv_label_set_text(ctx.boot.quiet_from_label, tr("Quiet from"));
    lv_obj_set_style_text_font(ctx.boot.quiet_from_label, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.boot.quiet_from_label, LV_ALIGN_TOP_MID, 0, 34);

    ctx.boot.chime_quiet_start_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_start_options,
        ctx.chime_quiet_start_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_quiet_start_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ctx.boot.chime_quiet_start_options, 260, 28);
    lv_obj_align(
        ctx.boot.chime_quiet_start_options,
        LV_ALIGN_TOP_MID, 0, 50);
    style_boot_options_matrix(
        ctx.boot.chime_quiet_start_options);
    lv_obj_set_style_pad_column(
        ctx.boot.chime_quiet_start_options, 18, 0);
    lv_obj_add_event_cb(
        ctx.boot.chime_quiet_start_options,
        chime_quiet_start_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.quiet_end_label = lv_label_create(chime_quiet_page);
    lv_label_set_text(ctx.boot.quiet_end_label, tr("Quiet ends"));
    lv_obj_set_style_text_font(ctx.boot.quiet_end_label, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.boot.quiet_end_label, LV_ALIGN_TOP_MID, 0, 84);

    ctx.boot.chime_quiet_end_options =
        lv_buttonmatrix_create(chime_quiet_page);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_end_options,
        ctx.chime_quiet_end_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.chime_quiet_end_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(
        ctx.boot.chime_quiet_end_options, 260, 28);
    lv_obj_align(
        ctx.boot.chime_quiet_end_options,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.chime_quiet_end_options);
    lv_obj_set_style_pad_column(
        ctx.boot.chime_quiet_end_options, 18, 0);
    lv_obj_add_event_cb(
        ctx.boot.chime_quiet_end_options,
        chime_quiet_end_event, LV_EVENT_VALUE_CHANGED, &ctx);

    lv_obj_t *wifi_page =
        ctx.boot.pages[BOOT_OPTIONS_WIFI];
    ctx.boot.wifi_enabled_options =
        lv_buttonmatrix_create(wifi_page);
    lv_buttonmatrix_set_map(
        ctx.boot.wifi_enabled_options, ctx.wifi_enabled_map);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.wifi_enabled_options,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl_all(
        ctx.boot.wifi_enabled_options,
        LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_one_checked(
        ctx.boot.wifi_enabled_options, true);
    lv_obj_set_size(
        ctx.boot.wifi_enabled_options, 260, 36);
    lv_obj_align(
        ctx.boot.wifi_enabled_options,
        LV_ALIGN_TOP_MID, 0, 0);
    style_boot_options_matrix(
        ctx.boot.wifi_enabled_options);
    lv_obj_add_event_cb(
        ctx.boot.wifi_enabled_options,
        wifi_enabled_event, LV_EVENT_VALUE_CHANGED, &ctx);

    ctx.boot.wifi_status = lv_label_create(wifi_page);
    lv_label_set_text(
        ctx.boot.wifi_status,
        tr("Wi-Fi disabled\nClock remains fully offline"));
    lv_obj_set_width(ctx.boot.wifi_status, 260);
    lv_obj_set_style_text_font(
        ctx.boot.wifi_status, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ctx.boot.wifi_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        ctx.boot.wifi_status,
        LV_ALIGN_TOP_MID, 0, 45);

    lv_obj_t *wifi_setup_button =
        create_action_button(ctx,
            wifi_page, tr("Setup Wi-Fi"), boot_wifi_setup_event);
    ctx.boot.wifi_setup_label =
        lv_obj_get_child(wifi_setup_button, 0);
    lv_obj_set_size(wifi_setup_button, 130, 46);
    lv_obj_align(wifi_setup_button, LV_ALIGN_BOTTOM_MID, -67, 0);
    if (!ctx.app.isLocal())
    {
        auto *access = create_action_button(ctx, wifi_page, tr("Web: 5 min"), [](lv_event_t *event) {
            auto &owner = event_context(event);
            owner.app.controlPanel().toggleMaintenance();
            update_wifi_options_ui(owner);
        });
        ctx.boot.maintenance_label = lv_obj_get_child(access, 0);
        lv_obj_set_size(access, 126, 46);
        lv_obj_align(access, LV_ALIGN_BOTTOM_MID, 67, 0);
    }
    else
    {
        lv_obj_set_size(wifi_setup_button, 260, 46);
        lv_obj_align(wifi_setup_button, LV_ALIGN_BOTTOM_MID, 0, 0);
    }

    lv_obj_t *start_page =
        ctx.boot.pages[BOOT_OPTIONS_START];
    lv_obj_t *clock_button =
        create_action_button(ctx, start_page, tr("Clock"),
                             boot_start_clock_event);
    ctx.boot.clock_button_label =
        lv_obj_get_child(clock_button, 0);
    lv_label_set_text(
        ctx.boot.clock_button_label, tr("Clock"));
    lv_obj_set_size(clock_button, 122, 82);
    lv_obj_align(clock_button, LV_ALIGN_TOP_LEFT, 8, 0);

    lv_obj_t *emulator_button =
        create_action_button(ctx, start_page, tr("Emulator\nNo alarms"),
                             boot_start_emulator_event);
    ctx.boot.emulator_button_label =
        lv_obj_get_child(emulator_button, 0);
    lv_obj_set_style_text_align(
        ctx.boot.emulator_button_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(emulator_button, 122, 82);
    lv_obj_align(emulator_button, LV_ALIGN_TOP_RIGHT, -8, 0);

    lv_obj_t *boot_mode_button =
        create_action_button(ctx,
            start_page, "", boot_mode_toggle_event);
    ctx.boot.boot_mode_button_label =
        lv_obj_get_child(boot_mode_button, 0);
    lv_obj_set_size(boot_mode_button, 260, 38);
    lv_obj_align(boot_mode_button, LV_ALIGN_BOTTOM_MID, 0, 0);
    update_boot_mode_button(ctx);

    lv_obj_t *tools_page =
        ctx.boot.pages[BOOT_OPTIONS_TOOLS];
    lv_obj_t *diagnostics_button =
        create_action_button(ctx, tools_page, tr("Diagnostics"),
                             boot_diagnostics_event);
    ctx.boot.diagnostics_button_label =
        lv_obj_get_child(diagnostics_button, 0);
    lv_obj_set_size(diagnostics_button, ctx.app.touchscreenAvailable() ? 260 : 126, 58);
    lv_obj_align(diagnostics_button, LV_ALIGN_TOP_LEFT, 0, 0);
    // The face shortcut strip needs a touchscreen. Keep a rotary entry
    // point for boards running without an FT6336.
    if (!ctx.app.touchscreenAvailable())
    {
        auto *apps = create_action_button(ctx, tools_page, "Apps", [](lv_event_t *event) {
            event_context(event).app.requestState(UiState::Plus);
        });
        lv_obj_set_size(apps, 126, 58);
        lv_obj_align(apps, LV_ALIGN_TOP_RIGHT, 0, 0);
    }

    ctx.boot.rtc_status = lv_label_create(tools_page);
    lv_label_set_text(ctx.boot.rtc_status, tr("RTC: checking..."));
    lv_obj_set_width(ctx.boot.rtc_status, 260);
    lv_obj_set_style_text_font(ctx.boot.rtc_status,
                               &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(ctx.boot.rtc_status,
                                LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        ctx.boot.rtc_status, LV_ALIGN_TOP_MID, 0, 72);

    lv_obj_t *calibration_label = lv_label_create(tools_page);
    ctx.boot.calibration_label = calibration_label;
    lv_label_set_text(
        calibration_label, tr("Press Clock for screen calibration"));
    lv_obj_set_style_text_font(calibration_label, &lv_font_chicago_8, 0);
    lv_obj_align(calibration_label, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t *update_page =
        ctx.boot.pages[BOOT_OPTIONS_UPDATE];
    ctx.boot.update_status =
        lv_label_create(update_page);
    lv_label_set_text(
        ctx.boot.update_status,
        tr("Checking for updates..."));
    lv_label_set_long_mode(
        ctx.boot.update_status,
        LV_LABEL_LONG_DOT);
    lv_obj_set_size(
        ctx.boot.update_status, 260, 56);
    lv_obj_set_style_text_font(
        ctx.boot.update_status,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ctx.boot.update_status,
        LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(
        ctx.boot.update_status, 3, 0);
    lv_obj_align(
        ctx.boot.update_status,
        LV_ALIGN_TOP_MID, 0, 4);

    ctx.boot.update_progress =
        lv_bar_create(update_page);
    lv_bar_set_range(
        ctx.boot.update_progress, 0, 100);
    lv_bar_set_value(
        ctx.boot.update_progress, 0, LV_ANIM_OFF);
    lv_obj_set_size(
        ctx.boot.update_progress, 220, 14);
    lv_obj_align(
        ctx.boot.update_progress,
        LV_ALIGN_TOP_MID, 0, 62);
    lv_obj_set_style_bg_color(
        ctx.boot.update_progress,
        lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(
        ctx.boot.update_progress,
        LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(
        ctx.boot.update_progress,
        lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(
        ctx.boot.update_progress,
        1, LV_PART_MAIN);
    lv_obj_set_style_radius(
        ctx.boot.update_progress,
        0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(
        ctx.boot.update_progress,
        2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(
        ctx.boot.update_progress,
        lv_color_black(), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(
        ctx.boot.update_progress,
        LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(
        ctx.boot.update_progress,
        0, LV_PART_INDICATOR);
    lv_obj_add_flag(
        ctx.boot.update_progress,
        LV_OBJ_FLAG_HIDDEN);

    ctx.boot.update_refresh_assets =
        create_action_button(ctx,
            update_page, tr("Refresh Assets"),
            boot_update_refresh_assets_event);
    ctx.boot.update_refresh_assets_label =
        lv_obj_get_child(
            ctx.boot.update_refresh_assets, 0);
    lv_obj_set_size(
        ctx.boot.update_refresh_assets, 164, 26);
    lv_obj_align(
        ctx.boot.update_refresh_assets,
        LV_ALIGN_TOP_MID, 0, 56);

    ctx.boot.update_primary =
        create_action_button(ctx,
            update_page, tr("Check Now"),
            boot_update_primary_event);
    ctx.boot.update_primary_label =
        lv_obj_get_child(
            ctx.boot.update_primary, 0);
    lv_obj_set_size(
        ctx.boot.update_primary, 84, 40);
    lv_obj_align(
        ctx.boot.update_primary,
        LV_ALIGN_BOTTOM_MID, 0, 0);

    ctx.boot.update_later =
        create_action_button(ctx,
            update_page, tr("Later"),
            boot_update_later_event);
    ctx.boot.update_later_label =
        lv_obj_get_child(
            ctx.boot.update_later, 0);
    lv_obj_set_size(
        ctx.boot.update_later, 84, 40);
    lv_obj_align(
        ctx.boot.update_later,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(
        ctx.boot.update_later,
        LV_OBJ_FLAG_HIDDEN);

    ctx.boot.update_ignore =
        create_action_button(ctx,
            update_page, tr("Ignore"),
            boot_update_ignore_event);
    ctx.boot.update_ignore_label =
        lv_obj_get_child(
            ctx.boot.update_ignore, 0);
    lv_obj_set_size(
        ctx.boot.update_ignore, 84, 40);
    lv_obj_align(
        ctx.boot.update_ignore,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_flag(
        ctx.boot.update_ignore,
        LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *about_page =
        ctx.boot.pages[BOOT_OPTIONS_ABOUT];

    ctx.boot.about_author =
        lv_label_create(about_page);
    lv_label_set_text(
        ctx.boot.about_author,
        tr("Author: fensoft"));
    lv_obj_set_style_text_font(
        ctx.boot.about_author,
        &lv_font_chicago_8, 0);
    lv_obj_align(
        ctx.boot.about_author,
        LV_ALIGN_TOP_LEFT, 0, 0);

    ctx.boot.about_link =
        lv_label_create(about_page);
    lv_label_set_text(
        ctx.boot.about_link,
        "github.com/fensoft/\nmaclock");
    lv_obj_set_style_text_font(
        ctx.boot.about_link,
        &lv_font_chicago_8, 0);
    lv_obj_set_style_text_line_space(
        ctx.boot.about_link, 2, 0);
    lv_obj_align(
        ctx.boot.about_link,
        LV_ALIGN_TOP_LEFT, 0, 18);

    ctx.boot.about_logo =
        lv_image_create(about_page);
    lv_image_set_src(
        ctx.boot.about_logo, &fensoft_logo);
    lv_obj_set_size(
        ctx.boot.about_logo, 64, 64);
    lv_image_set_inner_align(
        ctx.boot.about_logo, LV_IMAGE_ALIGN_CONTAIN);
    lv_obj_align(
        ctx.boot.about_logo,
        LV_ALIGN_TOP_LEFT, 4, 56);

    ctx.boot.about_qr =
        lv_qrcode_create(about_page);
    lv_qrcode_set_size(
        ctx.boot.about_qr, 112);
    lv_qrcode_set_dark_color(
        ctx.boot.about_qr, lv_color_black());
    lv_qrcode_set_light_color(
        ctx.boot.about_qr, lv_color_white());
    lv_qrcode_set_quiet_zone(
        ctx.boot.about_qr, true);
    lv_qrcode_set_data(
        ctx.boot.about_qr,
        "https://github.com/fensoft/maclock");
    lv_obj_align(
        ctx.boot.about_qr,
        LV_ALIGN_RIGHT_MID, 0, 0);

    ctx.boot.previous =
        create_action_button(ctx,
            ctx.boot.panel, tr("Previous"),
            boot_options_previous_event);
    lv_obj_set_size(ctx.boot.previous, 84, 40);
    lv_obj_align(
        ctx.boot.previous,
        LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ctx.boot.previous_label =
        lv_obj_get_child(ctx.boot.previous, 0);

    ctx.boot.exit =
        create_action_button(ctx,
            ctx.boot.panel, tr("Exit"),
            boot_exit_event);
    lv_obj_set_size(ctx.boot.exit, 84, 40);
    lv_obj_align(
        ctx.boot.exit,
        LV_ALIGN_BOTTOM_MID, 0, 0);
    ctx.boot.exit_label =
        lv_obj_get_child(ctx.boot.exit, 0);

    ctx.boot.next =
        create_action_button(ctx,
            ctx.boot.panel, tr("Next"),
            boot_options_next_event);
    lv_obj_set_size(ctx.boot.next, 84, 40);
    lv_obj_align(
        ctx.boot.next,
        LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    ctx.boot.next_label =
        lv_obj_get_child(ctx.boot.next, 0);

    lv_obj_add_flag(ctx.boot.panel, LV_OBJ_FLAG_HIDDEN);
    ctx.boot.setPage(BOOT_OPTIONS_HOME);
}

void BootOptionsView::show()
{
    lv_buttonmatrix_clear_button_ctrl_all(ctx.boot.brightness_options,
                                          LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_button_ctrl(ctx.boot.brightness_options,
                                    (uint32_t)ctx.settings.boot_brightness,
                                    LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_selected_button(
        ctx.boot.brightness_options,
        (uint32_t)ctx.settings.boot_brightness);

    update_boot_mode_button(ctx);
    update_regional_options_ui(ctx);
    update_face_customization_options_ui(ctx);
    update_clock_face_selection(ctx, true);
    update_screensaver_mode_button(ctx, true);
    update_screensaver_delay_selection(ctx, true);
    update_language_selection(ctx, true);
    update_night_options_ui(ctx);
    update_chime_options_ui(ctx);
    update_wifi_options_ui(ctx);
    ctx.boot.refreshUpdate();
    ctx.boot.setPage(
        ctx.boot.page_on_show);
    ctx.boot.page_on_show =
        BOOT_OPTIONS_HOME;

    char rtc_status[64];
    if (format_rtc_health(ctx, rtc_status, sizeof(rtc_status)))
    {
        lv_obj_add_flag(ctx.boot.rtc_status, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_label_set_text(ctx.boot.rtc_status, rtc_status);
        lv_obj_clear_flag(ctx.boot.rtc_status, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(ctx.boot.panel, LV_OBJ_FLAG_HIDDEN);
}
