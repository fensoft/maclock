#include "view_actions.h"

void UiShell::init()
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    ctx.shell.background = lv_image_create(scr);
    ctx.shell.background_buf = load_png_once("S:/background.png");
    set_image_src(ctx.shell.background, ctx.shell.background_buf,
        "S:/background.png");
    lv_obj_center(ctx.shell.background);

    ctx.shell.corners = lv_image_create(scr);
    ctx.shell.corners_buf = load_png_once("S:/corners.png");
    set_image_src(ctx.shell.corners, ctx.shell.corners_buf,
        "S:/corners.png");
    lv_obj_center(ctx.shell.corners);

    ctx.shell.white_bar = lv_obj_create(scr);
    lv_obj_remove_flag(ctx.shell.white_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(ctx.shell.white_bar);
    lv_obj_set_size(ctx.shell.white_bar, lv_pct(100), 19);
    lv_obj_set_pos(ctx.shell.white_bar, 0, 0);
    lv_obj_set_style_bg_color(ctx.shell.white_bar, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ctx.shell.white_bar, LV_OPA_COVER, 0);

    ctx.shell.black_line = lv_obj_create(scr);
    lv_obj_remove_flag(ctx.shell.black_line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(ctx.shell.black_line);
    lv_obj_set_size(ctx.shell.black_line, lv_pct(100), 1);
    lv_obj_set_pos(ctx.shell.black_line, 0, 19);
    lv_obj_set_style_bg_color(ctx.shell.black_line, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(ctx.shell.black_line, LV_OPA_COVER, 0);
    ctx.shell.disk_missing_1_buf = load_png_once("S:/disk_missing_1.png");
    ctx.shell.disk_missing_2_buf = load_png_once("S:/disk_missing_2.png");
    ctx.shell.boot_buf = load_png_once("S:/boot.png");
    ctx.shell.plugin_buf = load_png_once("S:/plugin.png");
    ctx.shell.plugin_missing_buf = make_plugin_missing_buf(ctx.shell.plugin_buf);

    ctx.shell.disk_missing_1 = lv_image_create(scr);
    set_image_src(ctx.shell.disk_missing_1, ctx.shell.disk_missing_1_buf, "S:/disk_missing_1.png");
    lv_obj_center(ctx.shell.disk_missing_1);

    ctx.shell.disk_missing_2 = lv_image_create(scr);
    set_image_src(ctx.shell.disk_missing_2, ctx.shell.disk_missing_2_buf, "S:/disk_missing_2.png");
    lv_obj_center(ctx.shell.disk_missing_2);

    ctx.shell.boot = lv_image_create(scr);
    set_image_src(ctx.shell.boot, ctx.shell.boot_buf, "S:/boot.png");
    lv_obj_center(ctx.shell.boot);

    ctx.shell.boot_message = lv_label_create(ctx.shell.boot);
    lv_obj_remove_style_all(ctx.shell.boot_message);
    lv_obj_set_size(ctx.shell.boot_message, 188, 24);
    lv_obj_set_pos(ctx.shell.boot_message, 68, 25);
    lv_obj_set_style_bg_opa(
        ctx.shell.boot_message, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(
        ctx.shell.boot_message, lv_color_white(), 0);
    lv_obj_set_style_text_color(
        ctx.shell.boot_message, lv_color_black(), 0);
    lv_obj_set_style_text_font(
        ctx.shell.boot_message, &lv_font_chicago_8, 0);
    lv_obj_set_style_pad_left(ctx.shell.boot_message, 6, 0);
    lv_obj_set_style_pad_top(ctx.shell.boot_message, 2, 0);
    lv_label_set_long_mode(
        ctx.shell.boot_message, LV_LABEL_LONG_CLIP);
    ctx.shell.updateBootMessage();

    ctx.shell.boot_progress = lv_bar_create(ctx.shell.boot);
    lv_obj_remove_flag(
        ctx.shell.boot_progress, LV_OBJ_FLAG_SCROLLABLE);
    lv_bar_set_range(ctx.shell.boot_progress, 0, 100);
    lv_bar_set_value(ctx.shell.boot_progress, 0, LV_ANIM_OFF);
    lv_obj_set_size(ctx.shell.boot_progress, 176, 10);
    lv_obj_set_pos(ctx.shell.boot_progress, 74, 56);
    lv_obj_set_style_radius(ctx.shell.boot_progress, 0, 0);
    lv_obj_set_style_border_width(ctx.shell.boot_progress, 1, 0);
    lv_obj_set_style_border_color(
        ctx.shell.boot_progress, lv_color_black(), 0);
    lv_obj_set_style_bg_color(
        ctx.shell.boot_progress, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ctx.shell.boot_progress, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(
        ctx.shell.boot_progress, 0, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(
        ctx.shell.boot_progress, lv_color_black(),
        LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(
        ctx.shell.boot_progress, LV_OPA_COVER,
        LV_PART_INDICATOR);
    lv_obj_add_flag(
        ctx.shell.boot_progress, LV_OBJ_FLAG_HIDDEN);

    for (size_t i = 0; i < k_plugin_max; ++i)
    {
        ctx.shell.plugin_icons[i] = lv_image_create(scr);
        set_image_src(ctx.shell.plugin_icons[i], ctx.shell.plugin_buf, "S:/plugin.png");
    }

    ctx.clock.init(scr);
    ctx.app.dateTimeEditor().begin(scr, ctx.app);
    ctx.app.alarmView().begin(scr, ctx.app);
    ctx.app.timerView().begin(scr, ctx.app);

    ctx.calibration.label = lv_label_create(scr);
    lv_label_set_text(ctx.calibration.label, tr("Touch the crosshair"));
    lv_obj_set_style_text_font(ctx.calibration.label, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_letter_space(ctx.calibration.label, 1, 0);
    lv_obj_align(ctx.calibration.label, LV_ALIGN_TOP_MID, 0, 24);

    ctx.calibration.cross = lv_label_create(scr);
    lv_label_set_text(ctx.calibration.cross, "+");
    lv_obj_set_style_text_font(ctx.calibration.cross, &lv_font_chicago_32, 0);

    ctx.cursor = lv_image_create(scr);
    lv_image_set_src(ctx.cursor, "S:/cursor.png");
    lv_obj_clear_flag(ctx.cursor, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(ctx.cursor, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(scr, screen_touch_event, LV_EVENT_PRESSED, &ctx);

    ctx.boot.init(scr);
    ctx.diagnostics.init(scr);
    ctx.wifi_setup.init(scr);
    ctx.notification.init(scr);

    ctx.shell.hideAll();
}

bool MaclockApp::run_emulator()
{
    ui_.emulator_result = EmulatorResult::Busy;
    // The loop is the only transfer/HTTP producer. Once this check passes,
    // no new owner can start until it returns to tick().
    if (integrationBusy() || network_transfer_depth_ || this->updates().networkOperationActive() ||
        this->controlPanel().backgroundNetworkActive() ||
        ConfigurationArchive::recoveryPending() || !this->wifi().pause())
        return false;
    if (!this->input().suspendTask())
    {
        this->wifi().resume();
        return false;
    }
    if (!acquirePlayback())
    {
        this->input().resumeTask();
        this->wifi().resume();
        return false;
    }

    display().expireMirror(millis(), false);
    companion_.stopLive();
    this->controlPanel().stop();
    this->mqtt().stop(false);
    if (lv_is_initialized())
        lv_image_cache_drop(nullptr);
    hal_.emulatorModeChanged(true);
    ui_.emulator_result = minivmac();
    last_backlight_pwm_ = -1; // emulator owns PWM while active
    hal_.emulatorModeChanged(false);
    // Mini vMac restores the clock's I2S format itself.
    this->audio().resumeTask();
    --network_transfer_depth_;
    this->input().resumeTask();
    this->wifi().resume();
    if (ui_.emulator_result != EmulatorResult::Returned)
        Serial.printf("Emulator launch failed: %d\n", static_cast<int>(ui_.emulator_result));
    return ui_.emulator_result == EmulatorResult::Returned;
}

void DiagnosticsView::update(
    const DiagnosticsSnapshot &snapshot)
{
    const WifiModeSnapshot &wifi = snapshot.wifi;
    const char *network_state =
        !wifi.enabled
            ? tr("Disabled")
            : (wifi.portal_active
                   ? tr("Setup portal")
                   : (!wifi.configured
                          ? tr("Not configured")
                          : (wifi.connected
                                 ? tr("Online")
                                 : tr("Offline"))));
    const char *network_ssid =
        wifi.ssid[0] ? wifi.ssid : "--";
    char network_address[40];
    if (wifi.connected && wifi.ip_address[0])
    {
        snprintf(network_address, sizeof(network_address),
                 "%s / %ld dBm",
                 wifi.ip_address, (long)wifi.rssi);
    }
    else
    {
        snprintf(network_address, sizeof(network_address), "--");
    }

    char status[480];
    snprintf(status, sizeof(status),
             "%s: %s\n"
             "%s: %s\n"
             "%s: %s\n"
             "%s: %lld/%u\n"
             "%s: %s\n"
             "%s: %s\n"
             "%s: %s\n"
             "%-7s: %s\n"
             "%-7s: %s\n"
             "%-7s: %s\n"
             "%-7s: %s\n"
             "%s",
             tr("Clock"),
             snapshot.clock_pressed
                 ? tr("Pressed")
                 : tr("Released"),
             tr("Alarm"),
             snapshot.alarm_pressed
                 ? tr("Pressed")
                 : tr("Released"),
             tr("Floppy"),
             snapshot.floppy_inserted
                 ? tr("Inserted")
                 : tr("Empty"),
             tr("Encoder"),
             (long long)snapshot.encoder_position,
             (unsigned)kBrightnessMax,
             tr("Touch"),
             snapshot.touch_pressed
                 ? tr("Pressed")
                 : tr("Released"),
             tr("Touchscreen"),
             snapshot.touchscreen_present
                 ? tr("Present")
                 : tr("Missing"),
             tr("Charging"),
             snapshot.charging ? tr("Yes") : tr("No"),
             tr("I2C"),
             snapshot.i2c_devices[0]
                 ? snapshot.i2c_devices
                 : tr("None"),
             tr("Wi-Fi"),
             network_state,
             tr("SSID"),
             network_ssid,
             tr("IP/RSSI"),
             network_address,
             snapshot.rtc_status);
    lv_label_set_text(ctx.diagnostics.status, status);
}
