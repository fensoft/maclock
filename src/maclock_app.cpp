#include "ui/view_actions.h"

UiState advance_state(UiState state, uint8_t count)
{
    return static_cast<UiState>(
        static_cast<uint8_t>(state) + count);
}

void request_state(UiContext &ctx, UiState state)
{
    ctx.app.requestState(state);
}

MaclockApp::MaclockApp(MaclockHal &hal)
    : hal_(hal),
      rtc_service_(i2c_bus_),
      weather_service_(i2c_bus_),
      audio_service_(display_service_),
      timer_view_(timer_service_),
      owned_ui_(std::make_unique<UiContext>(*this, settings_)),
      ui_(*owned_ui_)
{
    maclock_install_hal(hal_);
}

void MaclockApp::requestState(UiState state)
{
    if (!touchscreen_available_ &&
        (state == UiState::Emulator ||
         state == UiState::Calibration))
    {
        Serial.println(
            state == UiState::Emulator
                ? "Emulator unavailable: touchscreen required"
                : "Calibration unavailable: touchscreen required");
        return;
    }
    requested_state_ = state;
}

void MaclockApp::syncUpdatePrompt(bool allowed)
{
    if (!allowed || !update_service_.consumePrompt())
        return;

    ui_.boot.standalone_update_prompt = true;
    ui_.boot.page_on_show =
        BOOT_OPTIONS_UPDATE;
    requestState(UI_STATE_BOOT_OPTIONS);
}

void MaclockApp::adjustRtc(const DateTime &date_time)
{
    this->rtc().adjust(date_time);
}

DateTime rtc_now(UiContext &ctx)
{
    return ctx.app.rtc().now();
}

ClockRenderSnapshot make_clock_snapshot(UiContext &ctx,
    unsigned long now_ms)
{
    ClockRenderSnapshot snapshot = {
        rtc_now(ctx),
        ctx.app.weather().read(),
        ctx.app.wifi().snapshot(),
        ctx.app.timer().soonestRemaining(now_ms) != 0,
        {},
        ctx.app.alarms().hasActiveIndicator()};
    if (snapshot.timer_active)
    {
        ctx.app.timer().formatRemaining(
            now_ms,
            snapshot.timer_remaining,
            sizeof(snapshot.timer_remaining));
    }
    return snapshot;
}

DiagnosticsSnapshot make_diagnostics_snapshot(UiContext &ctx)
{
    DiagnosticsSnapshot snapshot = {
        digitalRead(GPIO_CLOCK) == LOW,
        digitalRead(GPIO_ALARM) == LOW,
        digitalRead(GPIO_FLOPPY) == LOW,
        ctx.app.input().discreteTouchPressed(),
        ctx.app.touchscreenAvailable(),
        digitalRead(GPIO_CHARGING) == HIGH,
        ctx.app.input().encoderPosition(),
        {},
        {},
        ctx.app.wifi().snapshot()};

    static constexpr uint8_t addresses[] = {
        0x18, 0x38, 0x40, 0x47, 0x50, 0x68};
    size_t length = 0;
    for (uint8_t address : addresses)
    {
        if (!ctx.app.i2cBus().present(address))
            continue;
        const int written = snprintf(
            snapshot.i2c_devices + length,
            sizeof(snapshot.i2c_devices) - length,
            "%s0x%02X",
            length ? " " : "",
            address);
        if (written <= 0)
            break;
        length += static_cast<size_t>(written);
        if (length >= sizeof(snapshot.i2c_devices))
        {
            snapshot.i2c_devices[
                sizeof(snapshot.i2c_devices) - 1] = '\0';
            break;
        }
    }
    format_rtc_health(ctx,
        snapshot.rtc_status, sizeof(snapshot.rtc_status));
    return snapshot;
}

void MaclockApp::snoozeActiveAlarm()
{
    if (active_alarm_index_ < 0)
        return;

    this->audio().stop();
    this->alarms().snooze((size_t)active_alarm_index_, millis());
    active_alarm_index_ = -1;
    requestState(alert_return_state_);
}

void MaclockApp::dismissActiveAlarm()
{
    if (active_alarm_index_ < 0)
        return;

    this->audio().stop();
    active_alarm_index_ = -1;
    requestState(alert_return_state_);
}

void MaclockApp::dismissTimer()
{
    this->audio().stop();
    requestState(alert_return_state_);
}

bool format_rtc_health(UiContext &ctx, char *text, size_t text_size)
{
    return ctx.app.rtc().formatHealth(text, text_size);
}

static void cursor_hide_timer_cb(lv_timer_t *timer)
{
    auto &ctx = *static_cast<UiContext *>(lv_timer_get_user_data(timer));
    if (ctx.cursor)
        lv_obj_add_flag(ctx.cursor, LV_OBJ_FLAG_HIDDEN);
}

static void cursor_show_at(UiContext &ctx, const lv_point_t &p)
{
    if (!ctx.cursor)
        return;
    const int16_t hot_x = 0;
    const int16_t hot_y = 0;
    lv_obj_clear_flag(ctx.cursor, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(ctx.cursor, p.x - hot_x, p.y - hot_y);
    lv_obj_move_foreground(ctx.cursor);
    if (!ctx.cursor_timer)
        ctx.cursor_timer = lv_timer_create(cursor_hide_timer_cb, 2000, &ctx);
    else
        lv_timer_reset(ctx.cursor_timer);
}

void screen_touch_event(lv_event_t *e)
{
    auto &ctx = event_context(e);
    if (ctx.calibration.cross &&
        !lv_obj_has_flag(ctx.calibration.cross, LV_OBJ_FLAG_HIDDEN))
        return;
    lv_indev_t *indev = lv_indev_get_act();
    if (!indev)
        return;
    lv_point_t p;
    lv_indev_get_point(indev, &p);
    cursor_show_at(ctx, p);
}

void calib_set_cross_pos(UiContext &ctx, const lv_point_t &pt)
{
    if (!ctx.calibration.cross)
        return;
    lv_obj_t *scr = lv_screen_active();
    lv_obj_update_layout(ctx.calibration.cross);
    int w = lv_obj_get_width(ctx.calibration.cross);
    int h = lv_obj_get_height(ctx.calibration.cross);
    int sw = lv_obj_get_width(scr);
    int sh = lv_obj_get_height(scr);
    int x = pt.x - (w / 2);
    int y = pt.y - (h / 2);
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x > sw - w)
        x = sw - w;
    if (y > sh - h)
        y = sh - h;
    lv_obj_set_pos(ctx.calibration.cross, x, y);
}

bool calib_axis_bounds(uint16_t near_a, uint16_t near_b,
                              uint16_t far_a, uint16_t far_b,
                              int near_target, int far_target,
                              int screen_size,
                              uint16_t &edge_min, uint16_t &edge_max)
{
    const int32_t near_raw = ((int32_t)near_a + near_b + 1) / 2;
    const int32_t far_raw = ((int32_t)far_a + far_b + 1) / 2;
    const int32_t target_span = far_target - near_target;
    const int32_t raw_span = far_raw - near_raw;
    if (target_span <= 0 || raw_span <= 0 || screen_size <= 1)
        return false;

    int32_t min_raw =
        near_raw - (raw_span * near_target + target_span / 2) / target_span;
    int32_t max_raw =
        far_raw +
        (raw_span * (screen_size - 1 - far_target) + target_span / 2) /
            target_span;

    min_raw = constrain(min_raw, 0, UINT16_MAX);
    max_raw = constrain(max_raw, 0, UINT16_MAX);
    if (min_raw >= max_raw)
        return false;

    edge_min = (uint16_t)min_raw;
    edge_max = (uint16_t)max_raw;
    return true;
}

unsigned MaclockApp::idleDelayMs() const
{
    // Do not touch LVGL during a failed boot or synchronous emulation.
    if (boot_recovery_ || current_state_ != UiState::Normal)
        return 1;
    return loop_idle_ms(lv_timer_get_time_until_next(),
        requested_state_ != UiState::None || control_preview_pending_ ||
        clock_press_pending_ || alarm_press_pending_);
}

void MaclockApp::setBacklight(uint8_t pwm)
{
    if (last_backlight_pwm_ == pwm) return;
    analogWrite(TFT_BL_VAR, pwm);
    last_backlight_pwm_ = pwm;
}

void apply_boot_brightness(UiContext &ctx, BootBrightness choice, bool save_choice)
{
    ctx.settings.boot_brightness = choice;
    if (save_choice)
        ctx.app.settingsStore().saveBootBrightness(choice);

    int brightness = ctx.app.settingsStore().loadBrightness();
    if (choice == BOOT_BRIGHTNESS_LOWEST)
        brightness = 1;
    else if (choice == BOOT_BRIGHTNESS_HIGHEST)
        brightness = kBrightnessMax;

    ctx.app.input().setEncoderPosition(brightness);
    ctx.last_saved_encoder = brightness;
    ctx.app.setBacklight(brightness_to_pwm(brightness));
}

uint8_t adjusted_hour(uint8_t hour, int delta)
{
    return (uint8_t)((hour + delta + 24) % 24);
}

static bool time_in_interval(uint16_t current,
                             uint16_t start,
                             uint16_t end)
{
    if (start == end)
        return false;
    if (start < end)
        return current >= start && current < end;
    return current >= start || current < end;
}

NightDisplayState night_display_state(UiContext &ctx, const DateTime &current)
{
    if (!ctx.settings.night_mode.enabled ||
        !ctx.app.rtc().valid() ||
        current.year() < 2024)
    {
        return NIGHT_DISPLAY_NORMAL;
    }

    const uint16_t current_minutes =
        (uint16_t)current.hour() * 60 + current.minute();
    const uint16_t start_minutes =
        (uint16_t)ctx.settings.night_mode.start_hour * 60;
    const uint16_t end_minutes =
        (uint16_t)ctx.settings.night_mode.end_hour * 60;
    if (!time_in_interval(current_minutes, start_minutes, end_minutes))
        return NIGHT_DISPLAY_NORMAL;

    if (ctx.settings.night_mode.screen_off_enabled)
    {
        const uint16_t off_minutes =
            (uint16_t)ctx.settings.night_mode.screen_off_hour * 60;
        const uint16_t night_duration =
            (end_minutes + 1440 - start_minutes) % 1440;
        const uint16_t off_offset =
            (off_minutes + 1440 - start_minutes) % 1440;
        const uint16_t current_offset =
            (current_minutes + 1440 - start_minutes) % 1440;
        if (off_offset < night_duration && current_offset >= off_offset)
            return NIGHT_DISPLAY_OFF;
    }

    return NIGHT_DISPLAY_DIMMED;
}

static bool chime_quiet_now(UiContext &ctx, const DateTime &current)
{
    if (!ctx.settings.chime.quiet_enabled)
        return false;
    const uint16_t current_minutes =
        (uint16_t)current.hour() * 60 + current.minute();
    return time_in_interval(
        current_minutes,
        (uint16_t)ctx.settings.chime.quiet_start_hour * 60,
        (uint16_t)ctx.settings.chime.quiet_end_hour * 60);
}

void maybe_start_chime(UiContext &ctx, const DateTime &current)
{
    static uint32_t last_chime_minute = UINT32_MAX;
    if (ctx.settings.chime.mode == CHIME_MODE_OFF ||
        !ctx.app.rtc().valid() ||
        current.year() < 2024)
    {
        return;
    }

    const uint8_t minute = current.minute();
    const bool due =
        minute == 0 ||
        (ctx.settings.chime.mode == CHIME_MODE_QUARTER_HOUR &&
         (minute % 15) == 0);
    if (!due || current.second() > 4)
        return;

    const uint32_t minute_key = current.unixtime() / 60;
    if (minute_key == last_chime_minute)
        return;
    last_chime_minute = minute_key;

    if (chime_quiet_now(ctx, current) || ctx.app.audio().running())
        return;

    if (ctx.settings.chime.volume >= kAudioVolumeLevelCount)
        return;
    ctx.app.audio().play(
        SoundSelector::resolvePath(
            ctx.chime_sound_path, "/quack.mp3"),
        audio_volume_from_index(ctx.settings.chime.volume));
}

#ifdef MACLOCK_LOCAL
bool MaclockApp::showLocalManualPage(uint8_t page)
{
    if (page >= BOOT_OPTIONS_PAGE_COUNT)
        return false;
    if (current_state_ == UiState::BootOptions)
    {
        ui_.boot.setPage(
            static_cast<BootOptionsPage>(page));
        return true;
    }
    ui_.boot.page_on_show =
        static_cast<BootOptionsPage>(page);
    requestState(UiState::BootOptions);
    return true;
}
#endif
