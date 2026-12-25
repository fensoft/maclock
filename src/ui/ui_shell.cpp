#include "view_actions.h"

void DiagnosticsView::init(lv_obj_t *screen)
{
    ctx.diagnostics.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ctx.diagnostics.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ctx.diagnostics.panel, 286, 230);
    lv_obj_center(ctx.diagnostics.panel);
    lv_obj_set_style_bg_color(ctx.diagnostics.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ctx.diagnostics.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(ctx.diagnostics.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ctx.diagnostics.panel, 2, 0);
    lv_obj_set_style_radius(ctx.diagnostics.panel, 0, 0);
    lv_obj_set_style_pad_all(ctx.diagnostics.panel, 6, 0);

    ctx.diagnostics.title = lv_label_create(ctx.diagnostics.panel);
    lv_label_set_text(ctx.diagnostics.title, tr("Hardware Diagnostics"));
    lv_obj_set_style_text_font(ctx.diagnostics.title, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.diagnostics.title, LV_ALIGN_TOP_MID, 0, 0);

    ctx.diagnostics.status = lv_label_create(ctx.diagnostics.panel);
    lv_label_set_text(ctx.diagnostics.status, tr("Checking hardware..."));
    lv_obj_set_width(ctx.diagnostics.status, lv_pct(100));
    lv_obj_set_style_text_font(ctx.diagnostics.status,
                               &lv_font_chicago_8, 0);
    lv_obj_set_style_text_line_space(ctx.diagnostics.status, 0, 0);
    lv_obj_align(ctx.diagnostics.status, LV_ALIGN_TOP_LEFT, 0, 18);

    lv_obj_t *back_button =
        create_action_button(ctx, ctx.diagnostics.panel, tr("Back"),
                             diagnostics_back_event);
    ctx.diagnostics.back_label = lv_obj_get_child(back_button, 0);
    lv_obj_set_size(back_button, 80, 24);
    lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_add_flag(ctx.diagnostics.panel, LV_OBJ_FLAG_HIDDEN);
}

void update_wifi_setup_status_label(UiContext &ctx,
    const char *status)
{
    if (!ctx.wifi_setup.status)
        return;

    char setup_status[180];
    snprintf(
        setup_status, sizeof(setup_status),
        tr("Scan to join\nMaclock Setup\n"
           "(iPhone / Android)\n\n"
           "Open 192.168.4.1\n%s"),
        tr(status));
    lv_label_set_text(
        ctx.wifi_setup.status, setup_status);
}

void WifiSetupView::init(lv_obj_t *screen)
{
    ctx.wifi_setup.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        ctx.wifi_setup.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ctx.wifi_setup.panel, 286, 208);
    lv_obj_center(ctx.wifi_setup.panel);
    lv_obj_set_style_bg_color(
        ctx.wifi_setup.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.wifi_setup.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(
        ctx.wifi_setup.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(ctx.wifi_setup.panel, 2, 0);
    lv_obj_set_style_radius(ctx.wifi_setup.panel, 0, 0);
    lv_obj_set_style_pad_all(ctx.wifi_setup.panel, 8, 0);

    ctx.wifi_setup.title = lv_label_create(ctx.wifi_setup.panel);
    lv_label_set_text(ctx.wifi_setup.title, tr("Wi-Fi Setup"));
    lv_obj_set_style_text_font(ctx.wifi_setup.title, &lv_font_chicago_8, 0);
    lv_obj_align(ctx.wifi_setup.title, LV_ALIGN_TOP_MID, 0, 0);

    ctx.wifi_setup.qr =
        lv_qrcode_create(ctx.wifi_setup.panel);
    lv_qrcode_set_size(ctx.wifi_setup.qr, 112);
    lv_qrcode_set_dark_color(
        ctx.wifi_setup.qr, lv_color_black());
    lv_qrcode_set_light_color(
        ctx.wifi_setup.qr, lv_color_white());
    lv_qrcode_set_quiet_zone(
        ctx.wifi_setup.qr, true);
    // Standard Wi-Fi QR payload recognized by both iOS and Android.
    // The setup access point is intentionally open.
    lv_qrcode_set_data(
        ctx.wifi_setup.qr,
        "WIFI:T:nopass;S:Maclock Setup;;");
    lv_obj_align(
        ctx.wifi_setup.qr,
        LV_ALIGN_TOP_LEFT, 0, 24);

    ctx.wifi_setup.status =
        lv_label_create(ctx.wifi_setup.panel);
    update_wifi_setup_status_label(ctx,
        "Connect to Maclock Setup");
    lv_obj_set_width(ctx.wifi_setup.status, 140);
    lv_obj_set_style_text_font(
        ctx.wifi_setup.status, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        ctx.wifi_setup.status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(
        ctx.wifi_setup.status, 2, 0);
    lv_obj_align(
        ctx.wifi_setup.status, LV_ALIGN_TOP_RIGHT, 0, 28);

    lv_obj_t *back_button =
        create_action_button(ctx,
            ctx.wifi_setup.panel, tr("Back"),
            wifi_setup_back_event);
    ctx.wifi_setup.back_label = lv_obj_get_child(back_button, 0);
    lv_obj_set_size(back_button, 100, 38);
    lv_obj_align(back_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_add_flag(
        ctx.wifi_setup.panel, LV_OBJ_FLAG_HIDDEN);
}

void refresh_language_ui(UiContext &ctx)
{
    update_boot_translation_maps(ctx);
    if (!ctx.boot.panel)
        return;

    lv_buttonmatrix_set_map(
        ctx.boot.brightness_options, ctx.brightness_map);
    lv_buttonmatrix_set_map(
        ctx.boot.night_enabled_options, ctx.night_enabled_map);
    lv_buttonmatrix_set_map(
        ctx.boot.night_screen_options, ctx.night_screen_map);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_mode_options, ctx.chime_mode_map);
    lv_buttonmatrix_set_map(
        ctx.boot.chime_quiet_options, ctx.chime_quiet_map);
    lv_buttonmatrix_set_map(
        ctx.boot.wifi_enabled_options, ctx.wifi_enabled_map);

    lv_label_set_text(ctx.boot.brightness_label, tr("Brightness"));
    lv_label_set_text(
        ctx.boot.screensaver_delay_label,
        tr("Start after"));
    update_face_customization_options_ui(ctx);
    lv_label_set_text(ctx.boot.dim_from_label, tr("Dim from"));
    lv_label_set_text(ctx.boot.normal_at_label, tr("Normal at"));
    lv_label_set_text(ctx.boot.screen_off_label, tr("Screen off at"));
    lv_label_set_text(ctx.boot.quiet_from_label, tr("Quiet from"));
    lv_label_set_text(ctx.boot.quiet_end_label, tr("Quiet ends"));
    lv_label_set_text(ctx.boot.wifi_setup_label, tr("Setup Wi-Fi"));
    lv_label_set_text(ctx.boot.clock_button_label, tr("Clock"));
    lv_label_set_text(ctx.boot.emulator_button_label,
        ctx.app.touchscreenAvailable()
            ? tr("Emulator\nNo alarms") : tr("Touchscreen required"));
    update_boot_mode_button(ctx);
    lv_label_set_text(ctx.boot.diagnostics_button_label, tr("Diagnostics"));
    lv_label_set_text(
        ctx.boot.section_labels[BOOT_OPTIONS_SECTION_GENERAL],
        tr("General"));
    lv_label_set_text(
        ctx.boot.section_labels[BOOT_OPTIONS_SECTION_DISPLAY],
        tr("Display"));
    lv_label_set_text(
        ctx.boot.section_labels[BOOT_OPTIONS_SECTION_SOUND],
        tr("Sound"));
    lv_label_set_text(
        ctx.boot.section_labels[BOOT_OPTIONS_SECTION_SYSTEM],
        tr("System"));
    lv_label_set_text(
        ctx.boot.about_author,
        tr("Author: fensoft"));
    lv_label_set_text(
        ctx.boot.calibration_label,
        tr("Press Clock for screen calibration"));
    lv_label_set_text(
        ctx.boot.home_calibration_label,
        tr("Click again for calibration"));
    lv_label_set_text(ctx.boot.previous_label, tr("Previous"));
    lv_label_set_text(ctx.boot.next_label, tr("Next"));
    ctx.boot.chime_sound_selector.refreshLanguage();
    ctx.boot.refreshDateTime();

    lv_label_set_text(ctx.diagnostics.title, tr("Hardware Diagnostics"));
    lv_label_set_text(ctx.diagnostics.back_label, tr("Back"));
    lv_label_set_text(ctx.wifi_setup.title, tr("Wi-Fi Setup"));
    lv_label_set_text(ctx.wifi_setup.back_label, tr("Back"));
    update_wifi_setup_status_label(ctx,
        ctx.app.wifi().snapshot().status);
    ctx.shell.updateBootMessage();
    ctx.shell.updateMenuTitles();
    if (ctx.shell.clock_label)
        lv_label_set_text(ctx.shell.clock_label, tr("Clock"));
    lv_label_set_text(ctx.calibration.label, tr("Touch the crosshair"));

    ctx.app.alarmView().refreshLanguage();
    ctx.app.timerView().refreshLanguage();
    ctx.app.dateTimeEditor().refreshLanguage();
    update_language_selection(ctx, true);
    set_checked_button(
        ctx.boot.brightness_options,
        (uint32_t)ctx.settings.boot_brightness);
    update_regional_options_ui(ctx);
    update_face_customization_options_ui(ctx);
    update_clock_face_selection(ctx, true);
    update_screensaver_mode_button(ctx, true);
    update_screensaver_delay_selection(ctx, true);
    update_night_options_ui(ctx);
    update_chime_options_ui(ctx);
    update_wifi_options_ui(ctx);
    if (ctx.clock.custom_face)
    {
        ctx.clock.custom_loaded_name[0] = '\0';
        ctx.clock.custom_last_refresh_ms = 0;
    }
    ctx.boot.setPage(ctx.boot.page);
    ctx.diagnostics.update(make_diagnostics_snapshot(ctx));
}

void UiShell::hideAll()
{
    lv_obj_add_flag(ctx.shell.disk_missing_1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ctx.shell.disk_missing_2, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ctx.shell.boot, LV_OBJ_FLAG_HIDDEN);
    if (ctx.clock.screensaver)
        lv_obj_add_flag(
            ctx.clock.screensaver, LV_OBJ_FLAG_HIDDEN);
    if (ctx.boot.panel)
        lv_obj_add_flag(ctx.boot.panel, LV_OBJ_FLAG_HIDDEN);
    if (ctx.diagnostics.panel)
        lv_obj_add_flag(ctx.diagnostics.panel, LV_OBJ_FLAG_HIDDEN);
    if (ctx.wifi_setup.panel)
        lv_obj_add_flag(ctx.wifi_setup.panel, LV_OBJ_FLAG_HIDDEN);
    for (size_t i = 0; i < k_plugin_max; ++i)
    {
        if (ctx.shell.plugin_icons[i])
            lv_obj_add_flag(ctx.shell.plugin_icons[i], LV_OBJ_FLAG_HIDDEN);
    }
    ctx.app.dateTimeEditor().hide();
    ctx.app.alarmView().hide();
    ctx.app.timerView().hide();
    if (ctx.calibration.label)
        lv_obj_add_flag(ctx.calibration.label, LV_OBJ_FLAG_HIDDEN);
    if (ctx.calibration.cross)
        lv_obj_add_flag(ctx.calibration.cross, LV_OBJ_FLAG_HIDDEN);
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
    if (ctx.shell.background)
    {
        set_image_src(
            ctx.shell.background, ctx.shell.background_buf,
            "S:/background.png");
        set_image_src(
            ctx.shell.corners, ctx.shell.corners_buf,
            "S:/corners.png");
        set_image_src(
            ctx.shell.menu, ctx.shell.menu_buf, "S:/menu.png");
        set_image_src(
            ctx.shell.menu_right, ctx.shell.menu_right_buf,
            "S:/menu_right.png");
        set_image_src(
            ctx.shell.icon, ctx.shell.icon_buf, "S:/icon.png");
        set_image_src(
            ctx.shell.clock, ctx.shell.clock_buf, "S:/empty.png");
        set_image_src(
            ctx.shell.alarm_indicator,
            ctx.shell.alarm_indicator_buf,
            "S:/alarm_indicator.png");
        lv_image_set_src(
            ctx.shell.gauge_icon, "S:/cloudy.png");
        lv_obj_align(
            ctx.shell.icon, LV_ALIGN_TOP_RIGHT, -10, 30);
        lv_obj_center(ctx.shell.clock);
    }

    lv_draw_buf_t **buffers[] = {
        &ctx.shell.macos8_background_buf,
        &ctx.shell.macos8_corners_buf,
        &ctx.shell.macos8_menu_buf,
        &ctx.shell.macos8_floppy_buf,
        &ctx.shell.macos8_clock_buf,
        &ctx.shell.macos8_alarm_buf,
    };
    for (lv_draw_buf_t **buffer : buffers)
    {
        if (*buffer)
        {
            lv_draw_buf_destroy(*buffer);
            *buffer = nullptr;
        }
    }
    ctx.shell.macos8_assets_loaded = false;
}

void UiShell::applyMacintoshAppearance(bool macos8)
{
    if (!macos8)
    {
        ctx.shell.releaseMacOS8Assets();
        lv_obj_set_style_bg_color(
            ctx.shell.white_bar, lv_color_white(), 0);
        lv_obj_set_style_bg_color(
            ctx.shell.black_line, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ctx.shell.menu_titles, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(
            ctx.shell.menu_titles, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(
            ctx.shell.menu_titles, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ctx.shell.clock_label, lv_color_white(), 0);
        lv_obj_set_style_text_color(
            ctx.shell.clock_label, lv_color_black(), 0);
        for (lv_obj_t *label : {
                 ctx.shell.time, ctx.shell.time_meridiem,
                 ctx.shell.date, ctx.shell.temp})
        {
            lv_obj_set_style_text_color(label, lv_color_black(), 0);
        }
        lv_obj_set_style_bg_color(
            ctx.shell.gauge_line, lv_color_black(), 0);
        lv_obj_set_style_border_color(
            ctx.shell.gauge_box, lv_color_black(), 0);
        lv_obj_set_style_bg_color(
            ctx.shell.gauge_box, lv_color_white(), 0);
        return;
    }

    if (!ctx.shell.macos8_assets_loaded)
    {
        ctx.shell.releaseMacOS8Assets();
        #define LOAD_MACOS8_ASSET(field, name)                   \
            ctx.shell.field = load_png_once("S:/macos8_" name ".png")
        LOAD_MACOS8_ASSET(macos8_background_buf, "background");
        LOAD_MACOS8_ASSET(macos8_corners_buf, "corners");
        LOAD_MACOS8_ASSET(macos8_menu_buf, "menu");
        LOAD_MACOS8_ASSET(macos8_floppy_buf, "floppy");
        LOAD_MACOS8_ASSET(macos8_clock_buf, "empty");
        LOAD_MACOS8_ASSET(macos8_alarm_buf, "alarm");
#undef LOAD_MACOS8_ASSET

        ctx.shell.macos8_assets_loaded =
            ctx.shell.macos8_background_buf &&
            ctx.shell.macos8_corners_buf &&
            ctx.shell.macos8_menu_buf &&
            ctx.shell.macos8_floppy_buf &&
            ctx.shell.macos8_clock_buf &&
            ctx.shell.macos8_alarm_buf;
        if (!ctx.shell.macos8_assets_loaded)
        {
            Serial.println(
                "[UI] Mac OS 8 assets unavailable; "
                "using Macintosh appearance");
            ctx.shell.applyMacintoshAppearance(false);
            return;
        }
    }

    set_image_src(
        ctx.shell.background, ctx.shell.macos8_background_buf,
        "S:/macos8_background.png");
    set_image_src(
        ctx.shell.corners, ctx.shell.macos8_corners_buf,
        "S:/macos8_corners.png");
    set_image_src(
        ctx.shell.menu, ctx.shell.macos8_menu_buf,
        "S:/macos8_menu.png");
    set_image_src(
        ctx.shell.icon, ctx.shell.macos8_floppy_buf,
        "S:/macos8_floppy.png");
    set_image_src(
        ctx.shell.clock, ctx.shell.macos8_clock_buf,
        "S:/macos8_empty.png");
    set_image_src(
        ctx.shell.alarm_indicator, ctx.shell.macos8_alarm_buf,
        "S:/macos8_alarm.png");
    lv_image_set_src(
        ctx.shell.gauge_icon, "S:/macos8_cloudy.png");
    lv_obj_align(
        ctx.shell.icon, LV_ALIGN_TOP_RIGHT, -10, 30);
    lv_obj_center(ctx.shell.clock);

    const lv_color_t chrome = lv_color_hex(0xDDDDDD);
    const lv_color_t foreground = lv_color_black();
    const lv_color_t content = lv_color_white();
    const lv_color_t shadow = lv_color_hex(0x777777);
    lv_obj_set_style_bg_color(ctx.shell.white_bar, chrome, 0);
    lv_obj_set_style_bg_color(ctx.shell.black_line, shadow, 0);
    lv_obj_set_style_bg_color(ctx.shell.menu_titles, chrome, 0);
    lv_obj_set_style_bg_opa(
        ctx.shell.menu_titles, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(
        ctx.shell.menu_titles, foreground, 0);
    lv_obj_set_style_bg_color(ctx.shell.clock_label, chrome, 0);
    lv_obj_set_style_text_color(
        ctx.shell.clock_label, foreground, 0);
    for (lv_obj_t *label : {
             ctx.shell.time, ctx.shell.time_meridiem,
             ctx.shell.date, ctx.shell.temp})
    {
        lv_obj_set_style_text_color(label, foreground, 0);
    }
    lv_obj_set_style_bg_color(
        ctx.shell.gauge_line, foreground, 0);
    lv_obj_set_style_border_color(
        ctx.shell.gauge_box, foreground, 0);
    lv_obj_set_style_bg_color(
        ctx.shell.gauge_box, content, 0);
}

bool littlefs_exists(const char *path)
{
    return LittleFS.exists(path);
}

static float display_temperature(UiContext &ctx, float celsius)
{
    return ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
               ? celsius * 9.0f / 5.0f + 32.0f
               : celsius;
}

static char display_temperature_unit(UiContext &ctx)
{
    return ctx.settings.temperature_unit == UI_TEMPERATURE_FAHRENHEIT
               ? 'F'
               : 'C';
}

void format_display_date(UiContext &ctx,
    const DateTime &date, char *text, size_t text_size)
{
    char formatted_date[16];
    switch (ctx.settings.date_format)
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
