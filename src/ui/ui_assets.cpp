#include "view_actions.h"

void UiShell::init()
{
    lv_obj_t *scr = lv_screen_active();
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    ui().shell.background = lv_image_create(scr);
    ui().shell.background_buf = load_png_once("S:/background.png");
    set_image_src(ui().shell.background, ui().shell.background_buf,
        "S:/background.png");
    lv_obj_center(ui().shell.background);

    ui().shell.corners = lv_image_create(scr);
    ui().shell.corners_buf = load_png_once("S:/corners.png");
    set_image_src(ui().shell.corners, ui().shell.corners_buf,
        "S:/corners.png");
    lv_obj_center(ui().shell.corners);

    ui().shell.white_bar = lv_obj_create(scr);
    lv_obj_remove_flag(ui().shell.white_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(ui().shell.white_bar);
    lv_obj_set_size(ui().shell.white_bar, lv_pct(100), 19);
    lv_obj_set_pos(ui().shell.white_bar, 0, 0);
    lv_obj_set_style_bg_color(ui().shell.white_bar, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(ui().shell.white_bar, LV_OPA_COVER, 0);

    ui().shell.black_line = lv_obj_create(scr);
    lv_obj_remove_flag(ui().shell.black_line, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(ui().shell.black_line);
    lv_obj_set_size(ui().shell.black_line, lv_pct(100), 1);
    lv_obj_set_pos(ui().shell.black_line, 0, 19);
    lv_obj_set_style_bg_color(ui().shell.black_line, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(ui().shell.black_line, LV_OPA_COVER, 0);
    ui().shell.disk_missing_1_buf = load_png_once("S:/disk_missing_1.png");
    ui().shell.disk_missing_2_buf = load_png_once("S:/disk_missing_2.png");
    ui().shell.boot_buf = load_png_once("S:/boot.png");
    ui().shell.plugin_buf = load_png_once("S:/plugin.png");
    ui().shell.plugin_missing_buf = make_plugin_missing_buf(ui().shell.plugin_buf);

    ui().shell.disk_missing_1 = lv_image_create(scr);
    set_image_src(ui().shell.disk_missing_1, ui().shell.disk_missing_1_buf, "S:/disk_missing_1.png");
    lv_obj_center(ui().shell.disk_missing_1);

    ui().shell.disk_missing_2 = lv_image_create(scr);
    set_image_src(ui().shell.disk_missing_2, ui().shell.disk_missing_2_buf, "S:/disk_missing_2.png");
    lv_obj_center(ui().shell.disk_missing_2);

    ui().shell.boot = lv_image_create(scr);
    set_image_src(ui().shell.boot, ui().shell.boot_buf, "S:/boot.png");
    lv_obj_center(ui().shell.boot);

    ui().shell.boot_message = lv_label_create(ui().shell.boot);
    lv_obj_remove_style_all(ui().shell.boot_message);
    lv_obj_set_size(ui().shell.boot_message, 188, 24);
    lv_obj_set_pos(ui().shell.boot_message, 68, 25);
    lv_obj_set_style_bg_opa(
        ui().shell.boot_message, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(
        ui().shell.boot_message, lv_color_white(), 0);
    lv_obj_set_style_text_color(
        ui().shell.boot_message, lv_color_black(), 0);
    lv_obj_set_style_text_font(
        ui().shell.boot_message, &lv_font_chicago_8, 0);
    lv_obj_set_style_pad_left(ui().shell.boot_message, 6, 0);
    lv_obj_set_style_pad_top(ui().shell.boot_message, 2, 0);
    lv_label_set_long_mode(
        ui().shell.boot_message, LV_LABEL_LONG_CLIP);
    ui().shell.updateBootMessage();

    ui().shell.boot_progress = lv_bar_create(ui().shell.boot);
    lv_obj_remove_flag(
        ui().shell.boot_progress, LV_OBJ_FLAG_SCROLLABLE);
    lv_bar_set_range(ui().shell.boot_progress, 0, 100);
    lv_bar_set_value(ui().shell.boot_progress, 0, LV_ANIM_OFF);
    lv_obj_set_size(ui().shell.boot_progress, 176, 10);
    lv_obj_set_pos(ui().shell.boot_progress, 74, 56);
    lv_obj_set_style_radius(ui().shell.boot_progress, 0, 0);
    lv_obj_set_style_border_width(ui().shell.boot_progress, 1, 0);
    lv_obj_set_style_border_color(
        ui().shell.boot_progress, lv_color_black(), 0);
    lv_obj_set_style_bg_color(
        ui().shell.boot_progress, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        ui().shell.boot_progress, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(
        ui().shell.boot_progress, 0, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(
        ui().shell.boot_progress, lv_color_black(),
        LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(
        ui().shell.boot_progress, LV_OPA_COVER,
        LV_PART_INDICATOR);
    lv_obj_add_flag(
        ui().shell.boot_progress, LV_OBJ_FLAG_HIDDEN);

    for (size_t i = 0; i < k_plugin_max; ++i)
    {
        ui().shell.plugin_icons[i] = lv_image_create(scr);
        set_image_src(ui().shell.plugin_icons[i], ui().shell.plugin_buf, "S:/plugin.png");
    }

    ui().clock.init(scr);
    ui().app.dateTimeEditor().begin(scr, ui().app);
    ui().app.alarmView().begin(scr, ui().app);
    ui().app.timerView().begin(scr, ui().app);

    ui().calibration.label = lv_label_create(scr);
    lv_label_set_text(ui().calibration.label, tr("Touch the crosshair"));
    lv_obj_set_style_text_font(ui().calibration.label, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_letter_space(ui().calibration.label, 1, 0);
    lv_obj_align(ui().calibration.label, LV_ALIGN_TOP_MID, 0, 24);

    ui().calibration.cross = lv_label_create(scr);
    lv_label_set_text(ui().calibration.cross, "+");
    lv_obj_set_style_text_font(ui().calibration.cross, &lv_font_chicago_32, 0);

    ui().cursor = lv_image_create(scr);
    lv_image_set_src(ui().cursor, "S:/cursor.png");
    lv_obj_clear_flag(ui().cursor, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(ui().cursor, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(scr, screen_touch_event, LV_EVENT_PRESSED, NULL);

    ui().boot.init(scr);
    ui().diagnostics.init(scr);
    ui().wifi_setup.init(scr);
    ui().notification.init(scr);

    ui().shell.hideAll();
}

bool MaclockApp::run_emulator()
{
    ui_.emulator_result = EmulatorResult::Busy;
    // The loop is the only transfer/HTTP producer. Once this check passes,
    // no new owner can start until it returns to tick().
    if (network_transfer_depth_ || this->updates().networkOperationActive() ||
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

    this->controlPanel().stop();
    this->mqtt().stop(false);
    if (lv_is_initialized())
        lv_image_cache_drop(nullptr);
    maclock_hal().emulatorModeChanged(true);
    ui_.emulator_result = minivmac();
    last_backlight_pwm_ = -1; // emulator owns PWM while active
    maclock_hal().emulatorModeChanged(false);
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
    lv_label_set_text(ui().diagnostics.status, status);
}
