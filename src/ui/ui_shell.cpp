#include "view_actions.h"

void DiagnosticsView::init(lv_obj_t *screen)
{
    ui().diagnostics.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ui().diagnostics.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ui().diagnostics.panel, 286, 230);
    lv_obj_center(ui().diagnostics.panel);
    lv_obj_set_style_bg_color(ui().diagnostics.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ui().diagnostics.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(ui().diagnostics.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ui().diagnostics.panel, 2, 0);
    lv_obj_set_style_radius(ui().diagnostics.panel, 0, 0);
    lv_obj_set_style_pad_all(ui().diagnostics.panel, 6, 0);

    ui().diagnostics.title = lv_label_create(ui().diagnostics.panel);
    lv_label_set_text(ui().diagnostics.title, tr("Hardware Diagnostics"));
    lv_obj_set_style_text_font(ui().diagnostics.title, &lv_font_chicago_8, 0);
    lv_obj_align(ui().diagnostics.title, LV_ALIGN_TOP_MID, 0, 0);

    ui().diagnostics.status = lv_label_create(ui().diagnostics.panel);
    lv_label_set_text(ui().diagnostics.status, tr("Checking hardware..."));
    lv_obj_set_width(ui().diagnostics.status, lv_pct(100));
    lv_obj_set_style_text_font(ui().diagnostics.status,
                               &lv_font_chicago_8, 0);
    lv_obj_set_style_text_line_space(ui().diagnostics.status, 0, 0);
    lv_obj_align(ui().diagnostics.status, LV_ALIGN_TOP_LEFT, 0, 18);

    lv_obj_t *back_button =
        create_action_button(ui().diagnostics.panel, tr("Back"),
                             diagnostics_back_event);
    ui().diagnostics.back_label = lv_obj_get_child(back_button, 0);
    lv_obj_set_size(back_button, 80, 24);
    lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_add_flag(ui().diagnostics.panel, LV_OBJ_FLAG_HIDDEN);
}

void update_wifi_setup_status_label(
    const char *status)
{
    if (!ui().wifi_setup.status)
        return;

    char setup_status[180];
    snprintf(
        setup_status, sizeof(setup_status),
        tr("Scan to join\nMaclock Setup\n"
           "(iPhone / Android)\n\n"
           "Open 192.168.4.1\n%s"),
        tr(status));
    lv_label_set_text(
        ui().wifi_setup.status, setup_status);
}

void WifiSetupView::init(lv_obj_t *screen)
{
    ui().wifi_setup.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ui().wifi_setup.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ui().wifi_setup.panel, 286, 208);
    lv_obj_center(ui().wifi_setup.panel);
    lv_obj_set_style_bg_color(
        ui().wifi_setup.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().wifi_setup.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(
        ui().wifi_setup.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ui().wifi_setup.panel, 2, 0);
    lv_obj_set_style_radius(ui().wifi_setup.panel, 0, 0);
    lv_obj_set_style_pad_all(ui().wifi_setup.panel, 8, 0);

    ui().wifi_setup.title = lv_label_create(ui().wifi_setup.panel);
    lv_label_set_text(ui().wifi_setup.title, tr("Wi-Fi Setup"));
    lv_obj_set_style_text_font(ui().wifi_setup.title, &lv_font_chicago_8, 0);
    lv_obj_align(ui().wifi_setup.title, LV_ALIGN_TOP_MID, 0, 0);

    ui().wifi_setup.qr =
        lv_qrcode_create(ui().wifi_setup.panel);
    lv_qrcode_set_size(ui().wifi_setup.qr, 112);
    lv_qrcode_set_dark_color(
        ui().wifi_setup.qr, lv_color_black());
    lv_qrcode_set_light_color(
        ui().wifi_setup.qr, lv_color_white());
    lv_qrcode_set_quiet_zone(
        ui().wifi_setup.qr, true);
    // Standard Wi-Fi QR payload recognized by both iOS and Android.
    // The setup access point is intentionally open.
    lv_qrcode_set_data(
        ui().wifi_setup.qr,
        "WIFI:T:nopass;S:Maclock Setup;;");
    lv_obj_align(
        ui().wifi_setup.qr,
        LV_ALIGN_TOP_LEFT, 0, 24);

    ui().wifi_setup.status =
        lv_label_create(ui().wifi_setup.panel);
    update_wifi_setup_status_label(
        "Connect to Maclock Setup");
    lv_obj_set_width(ui().wifi_setup.status, 140);
    lv_obj_set_style_text_font(
        ui().wifi_setup.status, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ui().wifi_setup.status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(
        ui().wifi_setup.status, 2, 0);
    lv_obj_align(
        ui().wifi_setup.status, LV_ALIGN_TOP_RIGHT, 0, 28);

    lv_obj_t *back_button =
        create_action_button(
            ui().wifi_setup.panel, tr("Back"),
            wifi_setup_back_event);
    ui().wifi_setup.back_label = lv_obj_get_child(back_button, 0);
    lv_obj_set_size(back_button, 100, 38);
    lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_add_flag(
        ui().wifi_setup.panel, LV_OBJ_FLAG_HIDDEN);
}

void refresh_language_ui()
{
    update_boot_translation_maps();
    if (!ui().boot.panel)
        return;

    lv_buttonmatrix_set_map(
        ui().boot.brightness_options, ui().brightness_map);
    lv_buttonmatrix_set_map(
        ui().boot.night_enabled_options, ui().night_enabled_map);
    lv_buttonmatrix_set_map(
        ui().boot.night_screen_options, ui().night_screen_map);
    lv_buttonmatrix_set_map(
        ui().boot.chime_mode_options, ui().chime_mode_map);
    lv_buttonmatrix_set_map(
        ui().boot.chime_quiet_options, ui().chime_quiet_map);
    lv_buttonmatrix_set_map(
        ui().boot.wifi_enabled_options, ui().wifi_enabled_map);

    lv_label_set_text(ui().boot.brightness_label, tr("Brightness"));
    lv_label_set_text(
        ui().boot.screensaver_delay_label,
        tr("Start after"));
    update_face_customization_options_ui();
    lv_label_set_text(ui().boot.dim_from_label, tr("Dim from"));
    lv_label_set_text(ui().boot.normal_at_label, tr("Normal at"));
    lv_label_set_text(ui().boot.screen_off_label, tr("Screen off at"));
    lv_label_set_text(ui().boot.quiet_from_label, tr("Quiet from"));
    lv_label_set_text(ui().boot.quiet_end_label, tr("Quiet ends"));
    lv_label_set_text(ui().boot.wifi_setup_label, tr("Setup Wi-Fi"));
    lv_label_set_text(ui().boot.clock_button_label, tr("Clock"));
    lv_label_set_text(ui().boot.emulator_button_label,
        ui().app.touchscreenAvailable()
            ? tr("Emulator\nNo alarms") : tr("Touchscreen required"));
    update_boot_mode_button();
    lv_label_set_text(ui().boot.diagnostics_button_label, tr("Diagnostics"));
    lv_label_set_text(
        ui().boot.section_labels[BOOT_OPTIONS_SECTION_GENERAL],
        tr("General"));
    lv_label_set_text(
        ui().boot.section_labels[BOOT_OPTIONS_SECTION_DISPLAY],
        tr("Display"));
    lv_label_set_text(
        ui().boot.section_labels[BOOT_OPTIONS_SECTION_SOUND],
        tr("Sound"));
    lv_label_set_text(
        ui().boot.section_labels[BOOT_OPTIONS_SECTION_SYSTEM],
        tr("System"));
    lv_label_set_text(
        ui().boot.about_author,
        tr("Author: fensoft"));
    lv_label_set_text(
        ui().boot.calibration_label,
        tr("Press Clock for screen calibration"));
    lv_label_set_text(
        ui().boot.home_calibration_label,
        tr("Click again for calibration"));
    lv_label_set_text(ui().boot.previous_label, tr("Previous"));
    lv_label_set_text(ui().boot.next_label, tr("Next"));
    ui().boot.chime_sound_selector.refreshLanguage();
    ui().boot.refreshDateTime();

    lv_label_set_text(ui().diagnostics.title, tr("Hardware Diagnostics"));
    lv_label_set_text(ui().diagnostics.back_label, tr("Back"));
    lv_label_set_text(ui().wifi_setup.title, tr("Wi-Fi Setup"));
    lv_label_set_text(ui().wifi_setup.back_label, tr("Back"));
    update_wifi_setup_status_label(
        ui().app.wifi().snapshot().status);
    ui().shell.updateBootMessage();
    ui().shell.updateMenuTitles();
    if (ui().shell.clock_label)
        lv_label_set_text(ui().shell.clock_label, tr("Clock"));
    lv_label_set_text(ui().calibration.label, tr("Touch the crosshair"));

    ui().app.alarmView().refreshLanguage();
    ui().app.timerView().refreshLanguage();
    ui().app.dateTimeEditor().refreshLanguage();
    update_language_selection(true);
    set_checked_button(
        ui().boot.brightness_options,
        (uint32_t)ui().settings.boot_brightness);
    update_regional_options_ui();
    update_face_customization_options_ui();
    update_clock_face_selection(true);
    update_screensaver_mode_button(true);
    update_screensaver_delay_selection(true);
    update_night_options_ui();
    update_chime_options_ui();
    update_wifi_options_ui();
    if (ui().clock.custom_face)
    {
        ui().clock.custom_loaded_name[0] = '\0';
        ui().clock.custom_last_refresh_ms = 0;
    }
    ui().boot.setPage(ui().boot.page);
    ui().diagnostics.update(make_diagnostics_snapshot());
}

void UiShell::hideAll()
{
    lv_obj_add_flag(ui().shell.disk_missing_1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui().shell.disk_missing_2, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui().shell.boot, LV_OBJ_FLAG_HIDDEN);
    if (ui().clock.screensaver)
        lv_obj_add_flag(
            ui().clock.screensaver, LV_OBJ_FLAG_HIDDEN);
    if (ui().boot.panel)
        lv_obj_add_flag(ui().boot.panel, LV_OBJ_FLAG_HIDDEN);
    if (ui().diagnostics.panel)
        lv_obj_add_flag(ui().diagnostics.panel, LV_OBJ_FLAG_HIDDEN);
    if (ui().wifi_setup.panel)
        lv_obj_add_flag(ui().wifi_setup.panel, LV_OBJ_FLAG_HIDDEN);
    for (size_t i = 0; i < k_plugin_max; ++i)
    {
        if (ui().shell.plugin_icons[i])
            lv_obj_add_flag(ui().shell.plugin_icons[i], LV_OBJ_FLAG_HIDDEN);
    }
    ui().app.dateTimeEditor().hide();
    ui().app.alarmView().hide();
    ui().app.timerView().hide();
    if (ui().calibration.label)
        lv_obj_add_flag(ui().calibration.label, LV_OBJ_FLAG_HIDDEN);
    if (ui().calibration.cross)
        lv_obj_add_flag(ui().calibration.cross, LV_OBJ_FLAG_HIDDEN);
}

lv_draw_buf_t *load_png_once(const char *path)
{
    runtime_metrics::Scope profile(runtime_metrics::Metric::Image);
    lv_image_decoder_dsc_t dsc;
    // These long-lived assets already own a copy; avoid retaining another.
    lv_image_decoder_args_t args{};
    args.no_cache = true;
    args.stride_align = LV_DRAW_BUF_STRIDE_ALIGN != 1;
    if (lv_image_decoder_open(&dsc, path, &args) != LV_RESULT_OK)
        return NULL;

    lv_draw_buf_t *dup = lv_draw_buf_dup(dsc.decoded);
    lv_image_decoder_close(&dsc);
    return dup;
}

void replace_black_with_red(lv_draw_buf_t *buf)
{
    if (!buf)
        return;

    const lv_color_format_t cf = (lv_color_format_t)buf->header.cf;
    const uint32_t w = buf->header.w;
    const uint32_t h = buf->header.h;

    if (LV_COLOR_FORMAT_IS_INDEXED(cf))
    {
        const uint32_t palette_size = LV_COLOR_INDEXED_PALETTE_SIZE(cf);
        lv_color32_t *palette = (lv_color32_t *)buf->data;
        for (uint32_t i = 0; i < palette_size; ++i)
        {
            const lv_color32_t c = palette[i];
            if (c.red <= 8 && c.green <= 8 && c.blue <= 8 && c.alpha > 0)
                lv_draw_buf_set_palette(buf, (uint8_t)i, lv_color32_make(255, 0, 0, c.alpha));
        }
        return;
    }

    if (cf == LV_COLOR_FORMAT_RGB565)
    {
        const uint16_t red_565 = (uint16_t)0xF800;
        uint8_t *row = buf->data;
        const uint32_t stride = buf->header.stride;
        for (uint32_t y = 0; y < h; ++y)
        {
            uint16_t *px = (uint16_t *)row;
            for (uint32_t x = 0; x < w; ++x)
            {
                if (px[x] == 0x0000)
                    px[x] = red_565;
            }
            row += stride;
        }
        return;
    }

    if (cf == LV_COLOR_FORMAT_ARGB8888 || cf == LV_COLOR_FORMAT_XRGB8888 || cf == LV_COLOR_FORMAT_ARGB8888_PREMULTIPLIED)
    {
        uint8_t *row = buf->data;
        const uint32_t stride = buf->header.stride;
        for (uint32_t y = 0; y < h; ++y)
        {
            uint8_t *px = row;
            for (uint32_t x = 0; x < w; ++x)
            {
                uint8_t *b = &px[x * 4 + 0];
                uint8_t *g = &px[x * 4 + 1];
                uint8_t *r = &px[x * 4 + 2];
                uint8_t *a = &px[x * 4 + 3];
                if (*r <= 8 && *g <= 8 && *b <= 8 && *a > 0)
                {
                    *b = 0;
                    *g = 0;
                    *r = (cf == LV_COLOR_FORMAT_ARGB8888_PREMULTIPLIED) ? *a : 255;
                }
            }
            row += stride;
        }
    }
}

lv_draw_buf_t *make_plugin_missing_buf(lv_draw_buf_t *src)
{
    if (!src)
        return NULL;
    lv_draw_buf_t *dup = lv_draw_buf_dup(src);
    if (!dup)
        return NULL;
    replace_black_with_red(dup);
    return dup;
}

void set_image_src(lv_obj_t *img, lv_draw_buf_t *buf, const char *path)
{
    if (buf)
        lv_image_set_src(img, (const lv_image_dsc_t *)buf);
    else
        lv_image_set_src(img, path);
}

void UiShell::releaseMacOS8Assets()
{
    if (ui().shell.background)
    {
        set_image_src(
            ui().shell.background, ui().shell.background_buf,
            "S:/background.png");
        set_image_src(
            ui().shell.corners, ui().shell.corners_buf,
            "S:/corners.png");
        set_image_src(
            ui().shell.menu, ui().shell.menu_buf, "S:/menu.png");
        set_image_src(
            ui().shell.menu_right, ui().shell.menu_right_buf,
            "S:/menu_right.png");
        set_image_src(
            ui().shell.icon, ui().shell.icon_buf, "S:/icon.png");
        set_image_src(
            ui().shell.clock, ui().shell.clock_buf, "S:/empty.png");
        set_image_src(
            ui().shell.alarm_indicator,
            ui().shell.alarm_indicator_buf,
            "S:/alarm_indicator.png");
        lv_image_set_src(
            ui().shell.gauge_icon, "S:/cloudy.png");
        lv_obj_align(
            ui().shell.icon, LV_ALIGN_TOP_RIGHT, -10, 30);
        lv_obj_center(ui().shell.clock);
    }

    lv_draw_buf_t **buffers[] = {
        &ui().shell.macos8_background_buf,
        &ui().shell.macos8_corners_buf,
        &ui().shell.macos8_menu_buf,
        &ui().shell.macos8_floppy_buf,
        &ui().shell.macos8_clock_buf,
        &ui().shell.macos8_alarm_buf,
    };
    for (lv_draw_buf_t **buffer : buffers)
    {
        if (*buffer)
        {
            lv_draw_buf_destroy(*buffer);
            *buffer = nullptr;
        }
    }
    ui().shell.macos8_assets_loaded = false;
}

void UiShell::applyMacintoshAppearance(bool macos8)
{
    if (!macos8)
    {
        ui().shell.releaseMacOS8Assets();
        lv_obj_set_style_bg_color(
            ui().shell.white_bar, lv_color_white(), 0);
        lv_obj_set_style_bg_color(
            ui().shell.black_line, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ui().shell.menu_titles, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(
            ui().shell.menu_titles, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(
            ui().shell.menu_titles, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ui().shell.clock_label, lv_color_white(), 0);
        lv_obj_set_style_text_color(
            ui().shell.clock_label, lv_color_black(), 0);
        for (lv_obj_t *label : {
                 ui().shell.time, ui().shell.time_meridiem,
                 ui().shell.date, ui().shell.temp})
        {
            lv_obj_set_style_text_color(label, lv_color_black(), 0);
        }
        lv_obj_set_style_bg_color(
            ui().shell.gauge_line, lv_color_black(), 0);
        lv_obj_set_style_border_color(
            ui().shell.gauge_box, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ui().shell.gauge_box, lv_color_white(), 0);
        return;
    }

    if (!ui().shell.macos8_assets_loaded)
    {
        ui().shell.releaseMacOS8Assets();
        #define LOAD_MACOS8_ASSET(field, name)                   \
            ui().shell.field = load_png_once("S:/macos8_" name ".png")
        LOAD_MACOS8_ASSET(macos8_background_buf, "background");
        LOAD_MACOS8_ASSET(macos8_corners_buf, "corners");
        LOAD_MACOS8_ASSET(macos8_menu_buf, "menu");
        LOAD_MACOS8_ASSET(macos8_floppy_buf, "floppy");
        LOAD_MACOS8_ASSET(macos8_clock_buf, "empty");
        LOAD_MACOS8_ASSET(macos8_alarm_buf, "alarm");
#undef LOAD_MACOS8_ASSET

        ui().shell.macos8_assets_loaded =
            ui().shell.macos8_background_buf &&
            ui().shell.macos8_corners_buf &&
            ui().shell.macos8_menu_buf &&
            ui().shell.macos8_floppy_buf &&
            ui().shell.macos8_clock_buf &&
            ui().shell.macos8_alarm_buf;
        if (!ui().shell.macos8_assets_loaded)
        {
            Serial.println(
                "[UI] Mac OS 8 assets unavailable; "
                "using Macintosh appearance");
            ui().shell.applyMacintoshAppearance(false);
            return;
        }
    }

    set_image_src(
        ui().shell.background, ui().shell.macos8_background_buf,
        "S:/macos8_background.png");
    set_image_src(
        ui().shell.corners, ui().shell.macos8_corners_buf,
        "S:/macos8_corners.png");
    set_image_src(
        ui().shell.menu, ui().shell.macos8_menu_buf,
        "S:/macos8_menu.png");
    set_image_src(
        ui().shell.icon, ui().shell.macos8_floppy_buf,
        "S:/macos8_floppy.png");
    set_image_src(
        ui().shell.clock, ui().shell.macos8_clock_buf,
        "S:/macos8_empty.png");
    set_image_src(
        ui().shell.alarm_indicator, ui().shell.macos8_alarm_buf,
        "S:/macos8_alarm.png");
    lv_image_set_src(
        ui().shell.gauge_icon, "S:/macos8_cloudy.png");
    lv_obj_align(
        ui().shell.icon, LV_ALIGN_TOP_RIGHT, -10, 30);
    lv_obj_center(ui().shell.clock);

    const lv_color_t chrome = lv_color_hex(0xDDDDDD);
    const lv_color_t foreground = lv_color_black();
    const lv_color_t content = lv_color_white();
    const lv_color_t shadow = lv_color_hex(0x777777);
    lv_obj_set_style_bg_color(ui().shell.white_bar, chrome, 0);
    lv_obj_set_style_bg_color(ui().shell.black_line, shadow, 0);
    lv_obj_set_style_bg_color(ui().shell.menu_titles, chrome, 0);
    lv_obj_set_style_bg_opa(
        ui().shell.menu_titles, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(
        ui().shell.menu_titles, foreground, 0);
    lv_obj_set_style_bg_color(ui().shell.clock_label, chrome, 0);
    lv_obj_set_style_text_color(
        ui().shell.clock_label, foreground, 0);
    for (lv_obj_t *label : {
             ui().shell.time, ui().shell.time_meridiem,
             ui().shell.date, ui().shell.temp})
    {
        lv_obj_set_style_text_color(label, foreground, 0);
    }
    lv_obj_set_style_bg_color(
        ui().shell.gauge_line, foreground, 0);
    lv_obj_set_style_border_color(
        ui().shell.gauge_box, foreground, 0);
    lv_obj_set_style_bg_color(
        ui().shell.gauge_box, content, 0);
}

bool littlefs_exists(const char *path)
{
    return LittleFS.exists(path);
}

static float display_temperature(float celsius)
{
    return ui().settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
               ? celsius * 9.0f / 5.0f + 32.0f
               : celsius;
}

static char display_temperature_unit()
{
    return ui().settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
               ? 'F'
               : 'C';
}

void format_display_date(
    const DateTime &date, char *text, size_t text_size)
{
    char formatted_date[16];
    switch (ui().settings.date_format)
    {
    case UI_DATE_FORMAT_MDY:
        snprintf(
            formatted_date, sizeof(formatted_date),
            "%02d/%02d/%04d",
            date.month(), date.day(), date.year());
        break;
    case UI_DATE_FORMAT_YMD:
        snprintf(
            formatted_date, sizeof(formatted_date),
            "%04d-%02d-%02d",
            date.year(), date.month(), date.day());
        break;
    default:
        snprintf(
            formatted_date, sizeof(formatted_date),
            "%02d/%02d/%04d",
            date.day(), date.month(), date.year());
        break;
    }

    snprintf(text, text_size, "%s", formatted_date);
}
