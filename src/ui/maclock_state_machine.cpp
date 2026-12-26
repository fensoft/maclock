#include "view_actions.h"
#include "ui/navigation.h"

void MaclockApp::begin()
{
    hal_.begin();
    Serial.begin(115200);
    setBacklight(0);
    this->settingsStore().begin();
    ui_.settings = this->settingsStore().load();
    hal_.overrideBootEmulator(
        settings_.boot_floppy_emulator);
    localization_set_language(settings_.language);
    this->dateTimeEditor().setDateFormat(settings_.date_format);
    this->alarms().begin(this->settingsStore().preferences());
    this->wifi().begin(this->settingsStore().preferences());
    this->mqtt().begin(this->settingsStore().preferences(), *this);
    if (hal_.isLocal())
        this->wifi().startTask();
    const String saved_chime_path = this->settingsStore().loadChimePath(
        ui_.legacy_chime_sound_paths[settings_.chime.sound]);
    strlcpy(
        ui_.chime_sound_path, saved_chime_path.c_str(),
        sizeof(ui_.chime_sound_path));

    heap_caps_malloc_extmem_enable(0);
    const bool mounted = LittleFS.begin();
    EmulatorHardwareBridge::bind(this->display());
    this->display().beginPanel();
    auto show_recovery = [this](const char *detail)
    {
        boot_recovery_ = true;
        Serial.println(detail);
        auto &panel = this->display().tft();
        panel.fillScreen(TFT_BLACK);
        panel.setTextColor(TFT_WHITE, TFT_BLACK);
        panel.drawString("Maclock recovery", 12, 72);
        panel.drawString(detail, 12, 96);
        panel.drawString("Restart to retry. Storage not formatted.", 12, 120);
        apply_boot_brightness(ui_, settings_.boot_brightness, false);
    };
    if (!this->updates().begin(this->settingsStore().preferences(), mounted))
    {
        show_recovery(mounted ? "Asset recovery incomplete" : "LittleFS mount failed");
        return;
    }
    SoundSelector::scan();
    const String saved_startup_path =
        this->settingsStore().loadStartupSoundPath("/startup.mp3");
    strlcpy(
        ui_.startup_sound_path, saved_startup_path.c_str(),
        sizeof(ui_.startup_sound_path));
    ui_.startup_sound_volume =
        this->settingsStore().loadStartupSoundVolume(80);
    const String saved_floppy_path =
        this->settingsStore().loadFloppySoundPath("/floppy.mp3");
    strlcpy(
        ui_.floppy_sound_path, saved_floppy_path.c_str(),
        sizeof(ui_.floppy_sound_path));
    ui_.floppy_sound_volume =
        this->settingsStore().loadFloppySoundVolume(60);
    this->timer().begin(this->settingsStore().preferences());
    const bool recovering = ConfigurationArchive::recoveryPending();
    touch_eeprom_begin();
    this->input().begin();
    this->i2cBus().begin(I2C_SDA, I2C_SCL);
    touchscreen_available_ = this->i2cBus().present(0x38);
    touch_set_available(touchscreen_available_);
    Serial.println(
        touchscreen_available_
            ? "Touchscreen detected at 0x38"
            : "Touchscreen not detected; rotary navigation enabled");

    // LVGL renders a 304x224 viewport, not the full 320x240 panel.
    touch_init(
        this->display().tft().width() - 16,
        this->display().tft().height() - 16,
        this->display().tft().getRotation());
    if (touchscreen_available_)
        touch_load_calibration();

    apply_boot_brightness(ui_, settings_.boot_brightness, false);

    const bool boot_options_requested = !digitalRead(GPIO_CLOCK);
    hal_.appReady();
    bool emulator_returned_to_menu = false;

    const bool direct_emulator = !recovering && !boot_options_requested &&
        settings_.boot_floppy_emulator && touchscreen_available_;
    const bool defer_emulator = direct_emulator && this->updates().pendingValidation();
    if (direct_emulator && !defer_emulator) {
        if (!run_emulator())
            Serial.println("Emulator unavailable; opening Boot Options");
        emulator_returned_to_menu = true;
    }

    this->display().beginCodec();
    this->display().beginLvgl();
    this->display().beginLvglInput();
    this->display().registerLittleFs();
    ui_.shell.init();
    if (!touchscreen_available_)
    {
        if (ui_.boot.home_calibration_label)
            lv_obj_add_flag(
                ui_.boot.home_calibration_label,
                LV_OBJ_FLAG_HIDDEN);
        if (ui_.boot.calibration_label)
            lv_obj_add_flag(
                ui_.boot.calibration_label,
                LV_OBJ_FLAG_HIDDEN);
        if (ui_.boot.emulator_button_label)
        {
            lv_label_set_text(
                ui_.boot.emulator_button_label,
                tr("Touchscreen required"));
            lv_obj_add_state(
                lv_obj_get_parent(
                    ui_.boot.emulator_button_label),
                LV_STATE_DISABLED);
        }
        if (ui_.boot.boot_mode_button_label)
        {
            lv_label_set_text(
                ui_.boot.boot_mode_button_label,
                tr("Boot: Clock"));
            lv_obj_add_state(
                lv_obj_get_parent(
                    ui_.boot.boot_mode_button_label),
                LV_STATE_DISABLED);
        }
    }
    this->rtc().begin();
    {
        char rtc_status[64];
        format_rtc_health(ui_, rtc_status, sizeof(rtc_status));
        Serial.println(rtc_status);
    }

    pinMode(GPIO_CHARGING, INPUT_PULLDOWN);
    pinMode(GPIO_BAT_EN, OUTPUT);
    digitalWrite(GPIO_BAT_EN, 1);

    if (!ConfigurationArchive::recover(*this))
        Serial.println("Backup rollback incomplete; retaining recovery journal");
    this->controlPanel().begin(*this);
    companion_.begin();
    const bool input_ready = this->input().startTask();
    const bool audio_ready = this->audio().startTask();
    this->weather().begin();
    const bool display_ready = this->display().tft().width() == 320 &&
        this->display().tft().height() == 240 && lv_display_get_default();
    if (!input_ready)
        Serial.println("Input task unavailable; using loop polling");
    if (!audio_ready)
        Serial.println("Audio unavailable; visual alerts only");
    // A pending OTA must pass strict health checks. An already validated
    // image can fall back to loop polling and visible alerts.
    const bool strict = this->updates().pendingValidation();
    if (!this->updates().confirmBoot(display_ready, input_ready || !strict, audio_ready || !strict))
    {
        show_recovery("Boot validation failed");
        return;
    }
    if (defer_emulator)
    {
        if (!run_emulator())
            Serial.println("Emulator unavailable; opening Boot Options");
        emulator_returned_to_menu = true;
    }

    if (boot_options_requested || emulator_returned_to_menu)
        request_state(ui_, UI_STATE_BOOT_OPTIONS);
}

void MaclockApp::tick()
{
    runtime_metrics::beginLoop();
    runtime_metrics::Scope loop_profile(runtime_metrics::Metric::Loop);
    runtime_metrics::sampleStack(runtime_metrics::Task::Loop);
    hal_.pump();
    if (boot_recovery_)
    {
        delay(50);
        return;
    }
    unsigned long now = millis();
    InputSnapshot inputs = this->input().read();
    const bool remote_press = display().takeRemotePress();
    const bool screen_touch_pressed = touch_consume_press_edge() || remote_press;
    int observed_encoder = this->input().encoderPosition();
    bool rotary_activity =
        screensaver_last_encoder_ != INT32_MIN &&
        observed_encoder != screensaver_last_encoder_;
    if (inputs.clock || inputs.alarm || inputs.touch)
        runtime_metrics::input(inputs.edge_us);
    else if (rotary_activity)
        runtime_metrics::input(micros());
    screensaver_last_encoder_ = observed_encoder;
    this->timer().update(now);
    this->weather().poll(now);

    const auto is_rotary_menu = [](UiState state)
    {
        return state == UiState::SetDateTime ||
               state == UiState::BootOptions ||
               state == UiState::Diagnostics ||
               state == UiState::AlarmEditor ||
               state == UiState::AlarmRinging ||
               state == UiState::TimerEditor ||
               state == UiState::TimerFinished ||
               state == UiState::Plus || state == UiState::WifiSetup;
    };

    if (requested_state_ != UiState::None)
    {
        current_state_ = requested_state_;
        state_start_ms_ = now;
        requested_state_ = UiState::None;
    }
    if (current_state_ != UI_STATE_NORMAL)
        ui_.clock.hideCustomFace();

    if (last_state_ == UI_STATE_WIFI_SETUP &&
        current_state_ != UI_STATE_WIFI_SETUP)
    {
        this->wifi().stopPortal();
    }
    const WifiModeSnapshot wifi = this->wifi().snapshot();
    WifiModeSnapshot service_wifi = wifi;
    // Association and DHCP complete before the first forecast/NTP pass.
    // Keep other TCP/TLS clients idle until that pass has released the
    // Wi-Fi worker's network resources.
    service_wifi.connected = wifi.canUseServices();

    const bool update_prompt_allowed =
        current_state_ == UiState::Normal &&
        !this->audio().running() &&
        !ui_.clock.screensaver_active;
    const bool update_page_active =
        current_state_ == UI_STATE_BOOT_OPTIONS &&
        ui_.boot.page == BOOT_OPTIONS_UPDATE &&
        !this->audio().running();
    const bool provisioning = this->controlPanel().backgroundNetworkActive();
    const bool update_network_check_allowed =
        (update_prompt_allowed || update_page_active) && !provisioning && !integrationBusy();
    if (update_network_check_allowed &&
        this->updates().needsAssetRefresh(service_wifi))
        requestAssetRefresh();
    this->updates().tick(
        service_wifi, update_prompt_allowed,
        update_network_check_allowed);
    if (update_network_guard_active_ &&
        !this->updates().networkOperationActive())
    {
        endControlPanelNetworkTransfer();
        update_network_guard_active_ = false;
    }
    // A due check is deferred while provisioning owns the network. Keep
    // serving status and cancellation until the worker has released it.
    const bool update_network_active =
        this->updates().networkOperationActive() ||
        (!provisioning && !integrationBusy() && (current_state_ != UI_STATE_BOOT_OPTIONS || update_page_active) &&
         this->updates().needsNetworkCheck(service_wifi));

    if (current_state_ == UI_STATE_WIFI_SETUP)
    {
        this->controlPanel().stop();
        this->mqtt().stop(false);
    }
    else
    {
        WifiModeSnapshot control_wifi = service_wifi;
        if (update_network_active)
            control_wifi.connected = false;
        this->controlPanel().tick(control_wifi);
        // A streamed response can span many UI slices; refresh the time base.
        now = millis();
        const bool mqtt_display_allowed =
            current_state_ != UI_STATE_ALARM_RINGING &&
            current_state_ != UI_STATE_TIMER_FINISHED &&
            current_state_ != UI_STATE_EMULATOR;
        WifiModeSnapshot mqtt_wifi = service_wifi;
        if (this->controlPanel().backgroundNetworkActive() ||
            update_network_active)
            mqtt_wifi.connected = false;
        this->mqtt().tick(mqtt_wifi, mqtt_display_allowed, now);
    }
    if (this->mqtt().displayActive())
        full_brightness_until_ms_ = now + 2000;

    if (control_preview_pending_ &&
        static_cast<int32_t>(
            now - control_preview_due_ms_) >= 0)
    {
        control_preview_pending_ = false;
        this->audio().play(
            control_preview_sound_,
            control_preview_volume_);
    }

    uint32_t synchronized_epoch = 0;
    if (this->wifi().takeTimeSync(synchronized_epoch))
    {
        const auto source = this->rtc().adjust(DateTime(synchronized_epoch));
        Serial.printf("NTP: %s\n",
                      source == RtcService::Source::Hardware ? "RTC verified" :
                      source == RtcService::Source::Software ? "software clock only" :
                                                              "invalid time");
    }

    if (current_state_ != UI_STATE_EMULATOR &&
        (!last_alarm_check_ms_ || now - last_alarm_check_ms_ >= 250))
    {
        last_alarm_check_ms_ = now;
        const DateTime sample = rtc_now(ui_);
        if (this->rtc().valid())
            this->alarms().poll(sample, millis());
    }

    const auto policy = navigation::alerts(current_state_, last_state_, requested_state_,
                                            alert_return_state_, network_transfer_depth_ != 0);
    const bool resuming_alert = policy.resume;
    const int due_alarm = policy.alarm && this->rtc().valid() ? this->alarms().takeDue() : -1;
    // Keep countdowns audible in Configuration, but don't consume a pending
    // expiry while an alarm is being presented or the decoder is suspended.
    const bool due_timer = due_alarm < 0 && policy.timer && this->timer().takeFinished();
    if (due_alarm >= 0 || due_timer)
    {
        alert_return_state_ = policy.returnTo;
        active_alarm_index_ = due_alarm;
        control_preview_pending_ = false;
        current_state_ = due_alarm >= 0 ? UI_STATE_ALARM_RINGING : UI_STATE_TIMER_FINISHED;
        state_start_ms_ = now;
    }
    // A just-consumed update prompt must not navigate away from an alert
    // on its first frame.
    syncUpdatePrompt(update_prompt_allowed && current_state_ == UI_STATE_NORMAL);

    // The local HTTP handler runs on this loop. Inject one edge, never a
    // held GPIO level, and discard it if a local input or alert intervened.
    const auto control = display().takeMirrorControl();
    if (control != MirrorControl::None && current_state_ == last_state_ &&
        mirrorControlAllowed(control) && controlPanel().maintenanceAllowed() &&
        !inputs.clock && !inputs.alarm && !inputs.touch && !screen_touch_pressed &&
        !rotary_activity && !input().discreteTouchPressed() &&
        digitalRead(GPIO_CLOCK) && digitalRead(GPIO_ALARM))
    {
        inputs.clock = control == MirrorControl::Clock;
        inputs.alarm = control == MirrorControl::Alarm;
        inputs.touch = control == MirrorControl::Touch;
        if (control == MirrorControl::Left || control == MirrorControl::Right)
        {
            observed_encoder += control == MirrorControl::Right ? 1 : -1;
            input().setEncoderPosition(observed_encoder);
            screensaver_last_encoder_ = observed_encoder;
            rotary_activity = true;
        }
    }

    if (!last_night_check_ms_ || now - last_night_check_ms_ >= 1000)
    {
        const DateTime current = rtc_now(ui_);
        scheduled_display_state_ = night_display_state(ui_, current);
        if (current_state_ == UI_STATE_NORMAL ||
            current_state_ == UI_STATE_SET_DATETIME ||
            current_state_ == UI_STATE_ALARM_EDITOR ||
            current_state_ == UI_STATE_TIMER_EDITOR)
        {
            maybe_start_chime(ui_, current);
        }
        last_night_check_ms_ = now;
    }

    const bool temporary_wake_active =
        (int32_t)(full_brightness_until_ms_ - now) > 0;
    const bool wake_only = !last_backlight_pwm_ ||
        (current_state_ == UiState::Normal && !temporary_wake_active &&
         scheduled_display_state_ != NIGHT_DISPLAY_NORMAL);
    if (screen_touch_pressed && wake_only)
    {
        display().cancelHeldTouch();
        companion_.dismissShortcuts();
    }
    if (current_state_ == UI_STATE_NORMAL &&
        !ui_.clock.screensaver_active &&
        scheduled_display_state_ != NIGHT_DISPLAY_NORMAL &&
        !temporary_wake_active &&
        (inputs.clock || inputs.alarm))
    {
        full_brightness_until_ms_ = now + 10000;
        inputs.clock = false;
        inputs.alarm = false;
    }

    // The last applied PWM includes user brightness, night mode and alerts.
    // Keep LVGL input timers running in the dark so a touch can still wake us.
    const bool pause_render = face_render::pauseClock(last_backlight_pwm_,
        current_state_ == UI_STATE_NORMAL && current_state_ == last_state_,
        inputs.clock || inputs.alarm || inputs.touch || screen_touch_pressed ||
        display().mirroring() || rotary_activity || screensaver_launch_pending_ ||
        static_cast<int32_t>(full_brightness_until_ms_ - now) > 0);
    if (face_render::changed(ui_.clock.render_paused, pause_render))
    {
        lv_display_enable_invalidation(nullptr, !pause_render);
        if (!pause_render)
        {
            ui_.clock.last_update_ms = 0;
            ui_.clock.custom_line_ms = 0;
            ui_.clock.custom_last_refresh_ms = 0;
            ui_.clock.screensaver_snapshot_ms = 0;
            ui_.clock.screensaver_last_move_ms = 0;
            lv_obj_invalidate(lv_screen_active());
            lv_timer_ready(lv_display_get_refr_timer(nullptr));
        }
    }

    display().useClassicChrome(current_state_ == UiState::Plus);
    if (current_state_ != UiState::Normal || mqtt().displayActive() || screensaver_launch_pending_)
        companion_.dismissShortcuts();
    if (last_state_ == UiState::Plus && current_state_ != UiState::Plus)
        companion_.hide(current_state_ == UiState::AlarmRinging || current_state_ == UiState::TimerFinished);
    companion_.tick(now, inputs.floppy, current_state_ == UiState::Normal &&
                    requested_state_ == UiState::None && !network_transfer_depth_);
    switch (current_state_)
    {
    case UiState::Plus:
        if (last_state_ != current_state_)
        {
            clock_press_pending_ = alarm_press_pending_ = dual_key_handled_ = false;
            dual_key_hold_start_ms_ = 0;
        }
        if (rotary_activity || inputs.touch || screen_touch_pressed || inputs.clock || inputs.alarm ||
            clock_press_pending_ || alarm_press_pending_ || dual_key_hold_start_ms_)
            lv_display_trigger_activity(nullptr);
        companion_.show(ui_, now, last_state_ != current_state_);
        lv_timer_handler();
        handleClockKeys(inputs, now);
        break;
    case UiState::None:
        break;
    case UI_STATE_EMPTY_SCREEN: //  empty screen, start sound
        if (now - state_start_ms_ >= 0)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_timer_handler();
            startup_sound_started_ = this->audio().play(
                SoundSelector::resolvePath(
                    ui_.startup_sound_path, "/startup.mp3"),
                ui_.startup_sound_volume);
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
        break;
    case UI_STATE_WAIT_STARTUP_SOUND: // wait for end of startup sound
    {
        static constexpr uint32_t kStartupSoundTimeoutMs = 15000;
        if (!startup_sound_started_ ||
            this->audio().takeFinished() ||
            now - state_start_ms_ >= kStartupSoundTimeoutMs)
        {
            startup_sound_started_ = false;
            this->wifi().startTask();
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
    }
    break;
    case UI_STATE_WAIT_FLOPPY_1: // wait for floppy 1
        if (now - state_start_ms_ >= 1000)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.disk_missing_1, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_timer_handler();
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
        if (inputs.floppy)
        {
            current_state_ = advance_state(current_state_, 2);
            state_start_ms_ = now;
        }
        break;
    case UI_STATE_WAIT_FLOPPY_2: // wait for floppy 2
        if (now - state_start_ms_ >= 1000)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.disk_missing_2, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_timer_handler();

            current_state_ = static_cast<UiState>(
                static_cast<uint8_t>(current_state_) - 1);
            state_start_ms_ = now;
        }
        if (inputs.floppy)
        {
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
        break;
    case UI_STATE_FLOPPY_INSERTED: // floppy inserted, loading...
    {
        ui_.shell.hideAll();
        lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
        lv_timer_handler();
        floppy_sound_started_ = false;
    }
        requested_state_ = advance_state(current_state_);
        state_start_ms_ = now;
        break;
    case UI_STATE_BOOT_PLUGINS: // show boot screen + detected i2c plugins
        if (current_state_ != last_state_)
        {
            ui_.startup.use_legacy = !ui_.loading.begin(now);
            if (!ui_.startup.use_legacy)
            {
                floppy_sound_started_ = ui_.loading.soundPath()[0] &&
                    this->audio().play(ui_.loading.soundPath(),
                        ui_.loading.soundVolume(), true);
            }
            else
            {
            const uint8_t k_addrs[k_plugin_max] = {
                0x18, 0x38, this->weather().address(), 0x68};
            const int16_t margin_x = 8;
            const int16_t margin_y = 8;
            const int16_t spacing = 4;
            const int16_t icon_size = 32;
            ui_.startup.plugin_count = 0;
            ui_.startup.plugin_reveal = 0;
            ui_.startup.next_reveal_ms = now + (unsigned long)random(100, 301);
            for (size_t i = 0; i < k_plugin_max; ++i)
            {
                // Remove any previous RAM-backed source before releasing it.
                set_image_src(
                    ui_.shell.plugin_icons[i], ui_.shell.plugin_buf,
                    "S:/plugin.png");
                if (ui_.startup.plugin_buffers[i])
                {
                    lv_draw_buf_destroy(ui_.startup.plugin_buffers[i]);
                    ui_.startup.plugin_buffers[i] = nullptr;
                }
            }
            for (size_t i = 0; i < k_plugin_max; ++i)
            {
                const uint8_t addr = k_addrs[i];
                const size_t slot = ui_.startup.plugin_count;
                if (addr != 0 && this->i2cBus().present(addr) && ui_.startup.plugin_count < k_plugin_max)
                {
                    char fs_path[32];
                    char lv_path[36];
                    snprintf(fs_path, sizeof(fs_path), "/plugin_0x%02X.png", addr);
                    snprintf(lv_path, sizeof(lv_path), "S:/plugin_0x%02X.png", addr);
                    if (littlefs_exists(fs_path))
                    {
                        ui_.startup.plugin_buffers[slot] =
                            load_png_once(lv_path);
                        set_image_src(
                            ui_.shell.plugin_icons[slot],
                            ui_.startup.plugin_buffers[slot]
                                ? ui_.startup.plugin_buffers[slot]
                                : ui_.shell.plugin_buf,
                            "S:/plugin.png");
                    }
                    else
                        set_image_src(ui_.shell.plugin_icons[slot], ui_.shell.plugin_buf, "S:/plugin.png");
                    lv_obj_align(ui_.shell.plugin_icons[ui_.startup.plugin_count], LV_ALIGN_BOTTOM_LEFT,
                                 margin_x + (int16_t)ui_.startup.plugin_count * (icon_size + spacing),
                                 -margin_y);
                    ui_.startup.plugin_count++;
                }
                else
                {
                    char fs_path[32];
                    char lv_path[36];
                    snprintf(fs_path, sizeof(fs_path), "/plugin_0x%02X.png", addr);
                    snprintf(lv_path, sizeof(lv_path), "S:/plugin_0x%02X.png", addr);
                    if (littlefs_exists(fs_path))
                    {
                        lv_draw_buf_t *loaded = load_png_once(lv_path);
                        ui_.startup.plugin_buffers[slot] =
                            make_plugin_missing_buf(loaded);
                        if (loaded)
                            lv_draw_buf_destroy(loaded);
                        set_image_src(
                            ui_.shell.plugin_icons[slot],
                            ui_.startup.plugin_buffers[slot]
                                ? ui_.startup.plugin_buffers[slot]
                                : ui_.shell.plugin_missing_buf,
                            "S:/plugin.png");
                    }
                    else
                    {
                        set_image_src(ui_.shell.plugin_icons[ui_.startup.plugin_count], ui_.shell.plugin_missing_buf, "S:/plugin.png");
                    }
                    lv_obj_align(ui_.shell.plugin_icons[ui_.startup.plugin_count], LV_ALIGN_BOTTOM_LEFT,
                                 margin_x + (int16_t)ui_.startup.plugin_count * (icon_size + spacing),
                                 -margin_y);
                    ui_.startup.plugin_count++;
                }
            }
            for (size_t i = ui_.startup.plugin_count; i < k_plugin_max; ++i)
                lv_obj_add_flag(ui_.shell.plugin_icons[i], LV_OBJ_FLAG_HIDDEN);

            // Every image source is now RAM-backed. Audio can stream from
            // LittleFS while the icons are revealed without competing with
            // LVGL filesystem reads.
            floppy_sound_started_ = this->audio().play(
                SoundSelector::resolvePath(
                    ui_.floppy_sound_path, "/floppy.mp3"),
                ui_.floppy_sound_volume, true);
            }
        }
        if (now - state_start_ms_ >= 0)
        {
            ui_.shell.hideAll();
            if (!ui_.startup.use_legacy)
            {
                ui_.loading.show(now);
                lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
                lv_obj_move_foreground(ui_.shell.corners);
            }
            else
            {
                lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
                lv_obj_clear_flag(ui_.shell.boot, LV_OBJ_FLAG_HIDDEN);
                if (ui_.startup.plugin_reveal < ui_.startup.plugin_count && now >= ui_.startup.next_reveal_ms)
                {
                    ui_.startup.plugin_reveal++;
                    ui_.startup.next_reveal_ms = now + (unsigned long)random(200, 600);
                }
                for (size_t i = 0; i < ui_.startup.plugin_reveal; ++i)
                    lv_obj_clear_flag(ui_.shell.plugin_icons[i], LV_OBJ_FLAG_HIDDEN);
                lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            }
            lv_timer_handler();
        }
        if ((!ui_.startup.use_legacy && ui_.loading.finished(now)) ||
            (ui_.startup.use_legacy && now - state_start_ms_ >= 1500 &&
             ui_.startup.plugin_reveal == ui_.startup.plugin_count))
        {
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
        break;
    case UI_STATE_WAIT_FLOPPY_SOUND: // wait for end of floppy sound
    {
        static constexpr uint32_t kFloppySoundTimeoutMs = 15000;
        const bool sound_finished =
            this->audio().takeFinished();
        if (!floppy_sound_started_ || sound_finished ||
            now - state_start_ms_ >= kFloppySoundTimeoutMs)
        {
            floppy_sound_started_ = false;
            requested_state_ = advance_state(current_state_);
            state_start_ms_ = now;
        }
    }
    break;
    case UI_STATE_NORMAL: // normal state
    {
        if (pause_render)
        {
            lv_timer_handler();
            break;
        }
        if (current_state_ != last_state_)
        {
            ui_.loading.clear();
            this->wifi().startTask();
            ui_.clock.last_update_ms = 0;
            dual_key_hold_start_ms_ = 0;
            dual_key_handled_ = false;
            clock_press_pending_ = false;
            alarm_press_pending_ = false;
            ui_.clock.last_activity_ms = now;
            screensaver_last_encoder_ = observed_encoder;
            const ClockRenderSnapshot snapshot =
                make_clock_snapshot(ui_, now);
            ui_.clock.show(snapshot);
            ui_.clock.update(snapshot);
            lv_timer_handler();
        }

        if (screensaver_launch_pending_ &&
            screensaver_preview_mode_ != ScreensaverMode::Off)
        {
            screensaver_launch_pending_ = false;
            ui_.clock.last_activity_ms = now;
            ui_.clock.showScreensaver(screensaver_preview_mode_);
            screensaver_preview_mode_ = ScreensaverMode::Off;
            ui_.clock.updateScreensaver(
                make_clock_snapshot(ui_, now));
            lv_timer_handler();
            break;
        }

        const bool clock_activity =
            inputs.clock || inputs.alarm || inputs.touch ||
            screen_touch_pressed;
        if (ui_.clock.screensaver_active)
        {
            if (clock_activity)
            {
                ui_.clock.last_activity_ms = now;
                full_brightness_until_ms_ = now + 10000;
                inputs.clock = false;
                inputs.alarm = false;
                inputs.touch = false;
                dual_key_hold_start_ms_ = 0;
                dual_key_handled_ = false;
                clock_press_pending_ = false;
                alarm_press_pending_ = false;
                const ClockRenderSnapshot snapshot =
                    make_clock_snapshot(ui_, now);
                ui_.clock.show(snapshot);
                ui_.clock.update(snapshot);
            }
            else
            {
                if (!ui_.clock.screensaver_snapshot_ms ||
                    now - ui_.clock.screensaver_snapshot_ms >= 250)
                {
                    ui_.clock.screensaver_snapshot.current = rtc_now(ui_);
                    ui_.clock.screensaver_snapshot_ms = now;
                }
                ui_.clock.updateScreensaver(
                    ui_.clock.screensaver_snapshot);
            }
            lv_timer_handler();
            break;
        }

        if (clock_activity)
            ui_.clock.last_activity_ms = now;
        companion_.updateShortcuts(now);
        if (screen_touch_pressed && last_state_ == current_state_ &&
            requested_state_ == UiState::None && !mqtt().displayActive() &&
            !wake_only)
        {
            const auto point = remote_press ? display().remotePoint() : lv_point_t{touch_last_x, touch_last_y};
            companion_.clockTap(ui_, point.x, point.y, now);
        }
        const unsigned long screensaver_delay_ms =
            (unsigned long)
                ui_.screensaver_delays_minutes[
                    settings_.screensaver_delay_index] *
            60000UL;
        if (settings_.screensaver_mode != SCREENSAVER_OFF &&
            now - ui_.clock.last_activity_ms >=
                screensaver_delay_ms)
        {
            ui_.clock.showScreensaver(settings_.screensaver_mode);
            companion_.dismissShortcuts();
            ui_.clock.screensaver_snapshot.current = rtc_now(ui_);
            ui_.clock.screensaver_snapshot_ms = now;
            ui_.clock.updateScreensaver(
                ui_.clock.screensaver_snapshot);
            lv_timer_handler();
            break;
        }

        if (!ui_.clock.last_update_ms || now - ui_.clock.last_update_ms >= 100)
        {
            if (ui_.shell.icon)
                lv_obj_add_flag(ui_.shell.icon, LV_OBJ_FLAG_HIDDEN);
            ui_.clock.update(make_clock_snapshot(ui_, now));
            ui_.clock.last_update_ms = now;
        }
        else if (ui_.clock.custom_loaded && ui_.clock.custom_seconds_hand && settings_.face_customization.continuous_seconds &&
                 now - ui_.clock.custom_line_ms >= face_render::frameMs(
                     ui_.clock.custom_seconds_hand, settings_.face_customization.continuous_seconds))
        {
            // Interpolate hands between full snapshots without polling weather or widgets.
            ClockRenderSnapshot hands = {};
            hands.current = rtc_now(ui_);
            ui_.clock.refreshCustomFaceLines(hands);
        }
        lv_timer_handler();

        handleClockKeys(inputs, now);
        break;
    }
    case UI_STATE_SET_DATETIME: // change date/time
        if (current_state_ != last_state_ && !resuming_alert)
        {
            DateTime current = rtc_now(ui_);
            this->dateTimeEditor().enter(current);
        }
        if (now - state_start_ms_ >= 0)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.white_bar, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.black_line, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            this->dateTimeEditor().show();
            lv_timer_handler();
        }
        break;
    case UI_STATE_ALARM_EDITOR:
        if (current_state_ != last_state_)
            this->alarmView().enter(rtc_now(ui_), resuming_alert);
        ui_.shell.hideAll();
        lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.white_bar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.black_line, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
        this->alarmView().showEditor();
        lv_timer_handler();
        break;
    case UI_STATE_ALARM_RINGING:
        // Consecutive slots may ring without an intervening clock frame.
        if (due_alarm >= 0)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.white_bar, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.black_line, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            this->alarmView().showRinging((size_t)active_alarm_index_);
            active_alarm_volume_ =
                this->alarms().ringingVolume(
                    (size_t)active_alarm_index_, 0);
            this->audio().play(
                this->alarms().soundPath((size_t)active_alarm_index_),
                active_alarm_volume_);
        }
        if (active_alarm_index_ >= 0)
        {
            const uint32_t alarm_elapsed =
                now - state_start_ms_;
            this->alarmView().updateRinging(
                (size_t)active_alarm_index_,
                alarm_elapsed);
            const uint8_t ramp_volume =
                this->alarms().ringingVolume(
                    (size_t)active_alarm_index_,
                    alarm_elapsed);
            if (ramp_volume != active_alarm_volume_)
            {
                active_alarm_volume_ = ramp_volume;
                this->audio().setVolume(
                    active_alarm_volume_);
            }
        }
        lv_timer_handler();
        if (inputs.alarm || inputs.touch)
            this->snoozeActiveAlarm();
        else if (inputs.clock)
            this->dismissActiveAlarm();
        else if (this->audio().takeFinished() && active_alarm_index_ >= 0)
        {
            this->audio().play(
                this->alarms().soundPath((size_t)active_alarm_index_),
                active_alarm_volume_);
        }
        break;
    case UI_STATE_TIMER_EDITOR:
        if (current_state_ != last_state_)
            this->timerView().enter(now, resuming_alert);
        ui_.shell.hideAll();
        lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.white_bar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.black_line, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
        this->timerView().show(now);
        lv_timer_handler();
        break;
    case UI_STATE_TIMER_FINISHED:
        // A second timer can follow a dismissal without a clock frame.
        if (due_timer)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.white_bar, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.black_line, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            this->timerView().showFinished();
            this->audio().play(this->timer().finishedSound(), this->timer().finishedVolume());
        }
        lv_timer_handler();
        if (inputs.clock || inputs.alarm)
            this->dismissTimer();
        else if (this->audio().takeFinished())
            this->audio().play(this->timer().finishedSound(), this->timer().finishedVolume());
        break;
    case UI_STATE_BOOT_OPTIONS:
        if (current_state_ != last_state_)
        {
            ui_.boot.clock_armed = false;
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            ui_.boot.show();
            if (ui_.emulator_result != EmulatorResult::Returned)
                lv_label_set_text(ui_.boot.emulator_button_label,
                                  tr("Launch failed\nRetry"));
        }
        ui_.boot.tick(now);
        lv_timer_handler();
        if (!ui_.boot.clock_armed)
        {
            if (digitalRead(GPIO_CLOCK))
                ui_.boot.clock_armed = true;
        }
        else if (inputs.clock)
        {
            if (touchscreen_available_)
            {
                requested_state_ = UI_STATE_CALIBRATION;
                state_start_ms_ = now;
            }
        }
        break;
    case UI_STATE_EMULATOR:
        // A synchronous emulator session isn't loop latency.
        loop_profile.discard();
        runtime_metrics::loopState() = runtime_metrics::LoopState{};
        if (touchscreen_available_ && !run_emulator())
            Serial.println("Emulator unavailable; retry from Boot Options");
        requested_state_ = UI_STATE_BOOT_OPTIONS;
        state_start_ms_ = now;
        break;
    case UI_STATE_DIAGNOSTICS:
    {
        if (current_state_ != last_state_)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.diagnostics.panel, LV_OBJ_FLAG_HIDDEN);
            ui_.diagnostics.last_update_ms = 0;
        }
        if (!ui_.diagnostics.last_update_ms ||
            now - ui_.diagnostics.last_update_ms >= 250)
        {
            ui_.diagnostics.update(
                make_diagnostics_snapshot(ui_));
            lv_timer_handler();
            ui_.diagnostics.last_update_ms = now;
        }
        break;
    }
    case UI_STATE_WIFI_SETUP:
    {
        if (current_state_ != last_state_)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(
                ui_.wifi_setup.panel, LV_OBJ_FLAG_HIDDEN);
            this->controlPanel().stop();
            this->wifi().startPortal();
            ui_.wifi_setup.last_update_ms = 0;
        }
        this->wifi().processPortal();
        if (!ui_.wifi_setup.last_update_ms ||
            now - ui_.wifi_setup.last_update_ms >= 500)
        {
            const WifiModeSnapshot wifi = this->wifi().snapshot();
            update_wifi_setup_status_label(ui_,
                wifi.status);
            lv_timer_handler();
            ui_.wifi_setup.last_update_ms = now;
        }
        break;
    }
    case UI_STATE_CALIBRATION: // calibration screen
        if (inputs.clock)
        {
            requested_state_ = UI_STATE_BOOT_OPTIONS;
            state_start_ms_ = now;
            break;
        }
        if (current_state_ != last_state_)
        {
            lv_obj_t *scr = lv_screen_active();
            int w = lv_obj_get_width(scr);
            int h = lv_obj_get_height(scr);
            int margin = 16;
            ui_.calibration.targets[0] = {margin, margin};
            ui_.calibration.targets[1] = {w - 1 - margin, margin};
            ui_.calibration.targets[2] = {w - 1 - margin, h - 1 - margin};
            ui_.calibration.targets[3] = {margin, h - 1 - margin};
            ui_.calibration.step = 0;
            ui_.calibration.wait_release = false;
            ui_.calibration.sum_x = 0;
            ui_.calibration.sum_y = 0;
            ui_.calibration.sample_count = 0;
            if (ui_.cursor)
                lv_obj_add_flag(ui_.cursor, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text(ui_.calibration.label, tr("Touch the crosshair"));
            calib_set_cross_pos(ui_, ui_.calibration.targets[0]);
        }
        if (now - state_start_ms_ >= 0)
        {
            ui_.shell.hideAll();
            lv_obj_clear_flag(ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.calibration.label, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(ui_.calibration.cross, LV_OBJ_FLAG_HIDDEN);
            lv_timer_handler();
        }
        {
            uint16_t raw_x = 0;
            uint16_t raw_y = 0;
            bool complete;
            bool touched = touch_read_raw(raw_x, raw_y, &complete);
            if (!complete)
                break;
            if (touched && !ui_.calibration.wait_release)
            {
                ui_.calibration.wait_release = true;
                ui_.calibration.sum_x = 0;
                ui_.calibration.sum_y = 0;
                ui_.calibration.sample_count = 0;
            }
            if (touched && ui_.calibration.wait_release && ui_.calibration.sample_count < 64)
            {
                ui_.calibration.sum_x += raw_x;
                ui_.calibration.sum_y += raw_y;
                ui_.calibration.sample_count++;
            }
            if (!touched && ui_.calibration.wait_release)
            {
                ui_.calibration.wait_release = false;
                if (ui_.calibration.sample_count == 0)
                    break;
                ui_.calibration.raw_x[ui_.calibration.step] =
                    (ui_.calibration.sum_x + ui_.calibration.sample_count / 2) /
                    ui_.calibration.sample_count;
                ui_.calibration.raw_y[ui_.calibration.step] =
                    (ui_.calibration.sum_y + ui_.calibration.sample_count / 2) /
                    ui_.calibration.sample_count;
                ui_.calibration.step++;
                if (ui_.calibration.step < 4)
                {
                    calib_set_cross_pos(ui_, ui_.calibration.targets[ui_.calibration.step]);
                }
                else
                {
                    lv_obj_t *scr = lv_screen_active();
                    int w = lv_obj_get_width(scr);
                    int h = lv_obj_get_height(scr);
                    uint16_t minx = 0;
                    uint16_t maxx = 0;
                    uint16_t miny = 0;
                    uint16_t maxy = 0;
                    bool valid =
                        calib_axis_bounds(
                            ui_.calibration.raw_x[0], ui_.calibration.raw_x[3],
                            ui_.calibration.raw_x[1], ui_.calibration.raw_x[2],
                            ui_.calibration.targets[0].x, ui_.calibration.targets[1].x,
                            w, minx, maxx) &&
                        calib_axis_bounds(
                            ui_.calibration.raw_y[0], ui_.calibration.raw_y[1],
                            ui_.calibration.raw_y[3], ui_.calibration.raw_y[2],
                            ui_.calibration.targets[0].y, ui_.calibration.targets[3].y,
                            h, miny, maxy);
                    TouchCalibration candidate;
                    candidate.valid = true;
                    candidate.min_x = minx;
                    candidate.max_x = maxx;
                    candidate.min_y = miny;
                    candidate.max_y = maxy;
                    if (valid && touch_restore_calibration(candidate))
                    {
                        requested_state_ = UI_STATE_NORMAL;
                        state_start_ms_ = now;
                    }
                    else
                    {
                        ui_.calibration.step = 0;
                        lv_label_set_text(
                            ui_.calibration.label,
                            tr("Calibration failed - try again"));
                        calib_set_cross_pos(ui_, ui_.calibration.targets[0]);
                    }
                }
            }
        }
        break;
    }

    // A view change or face reload can raise a new sibling above an
    // unacknowledged notification. Never cover a pending alarm or timer.
    if (mqtt().displayActive() && current_state_ != UiState::AlarmRinging &&
        current_state_ != UiState::TimerFinished && ui_.notification.panel &&
        lv_obj_get_child(lv_screen_active(), -1) != ui_.notification.panel)
        lv_obj_move_foreground(ui_.notification.panel);

    const bool changed_state = last_state_ != current_state_;
    last_state_ = current_state_;

    const bool browse_apps = touchscreen_available_ && current_state_ == UiState::Plus && companion_.rotaryEnabled();
    const bool rotary_menu = browse_apps || (!touchscreen_available_ && is_rotary_menu(current_state_));
    if (rotary_menu != rotary_menu_active_)
    {
        if (rotary_menu)
        {
            rotary_brightness_position_ =
                observed_encoder < 0
                    ? 0
                    : (observed_encoder > kBrightnessMax
                           ? kBrightnessMax
                           : observed_encoder);
            rotary_last_position_ = observed_encoder;
            if (!browse_apps) rotary_navigator_.enter();
        }
        else
        {
            rotary_navigator_.leave();
            this->input().setEncoderPosition(
                rotary_brightness_position_);
            screensaver_last_encoder_ =
                rotary_brightness_position_;
        }
        rotary_menu_active_ = rotary_menu;
    }
    else if (changed_state && rotary_menu && !browse_apps)
        rotary_navigator_.refresh();
    if (rotary_menu_active_)
    {
        const int current_encoder =
            this->input().encoderPosition();
        const int delta = current_encoder - rotary_last_position_;
        if (delta)
        {
            if (browse_apps) companion_.turn(delta);
            else rotary_navigator_.move(delta > 0 ? 1 : -1);
            rotary_last_position_ = current_encoder;
        }
        if (!browse_apps && inputs.touch)
            rotary_navigator_.activate();
    }

    if (inputs.touch || inputs.clock || inputs.alarm ||
        screen_touch_pressed || (rotary_activity && rotary_menu)) {
        full_brightness_until_ms_ = now + 10000;
    } else if (rotary_activity) {
        full_brightness_until_ms_ = now;
    }

    int enc = rotary_menu_active_
                  ? rotary_brightness_position_
                  : this->input().encoderPosition();
    if (enc < 0)
        enc = 0;
    if (enc > kBrightnessMax)
        enc = kBrightnessMax;
    if (!rotary_menu_active_ &&
        enc != this->input().encoderPosition())
        this->input().setEncoderPosition(enc);
    const bool sunrise = current_state_ == UI_STATE_ALARM_RINGING &&
        active_alarm_index_ >= 0 && this->alarms().settings(active_alarm_index_).sunrise;
    const bool normal = current_state_ == UI_STATE_NORMAL;
    setBacklight(display_pwm(enc,
        static_cast<int32_t>(full_brightness_until_ms_ - now) > 0,
        normal && scheduled_display_state_ == NIGHT_DISPLAY_OFF,
        normal && scheduled_display_state_ == NIGHT_DISPLAY_DIMMED,
        sunrise, now - state_start_ms_));

    if (enc != ui_.last_saved_encoder && (now - last_encoder_save_ms_) >= 500)
    {
        this->settingsStore().saveBrightness((uint8_t)enc);
        ui_.last_saved_encoder = enc;
        last_encoder_save_ms_ = now;
    }
}

void MaclockApp::handleClockKeys(const InputSnapshot &inputs, unsigned long now)
{
    static constexpr unsigned long kDualKeyHoldMs = 2000;
    const bool clock_button_down = digitalRead(GPIO_CLOCK) == LOW;
    const bool alarm_button_down = digitalRead(GPIO_ALARM) == LOW;
    if (clock_button_down && alarm_button_down)
    {
        if (!dual_key_hold_start_ms_)
            dual_key_hold_start_ms_ = now;
        else if (!dual_key_handled_ &&
                 now - dual_key_hold_start_ms_ >= kDualKeyHoldMs)
        {
            dual_key_handled_ = true;
            clock_press_pending_ = false;
            alarm_press_pending_ = false;
            requested_state_ = UI_STATE_BOOT_OPTIONS;
            state_start_ms_ = now;
        }
    }
    else
    {
        dual_key_hold_start_ms_ = 0;
        if (!clock_button_down && !alarm_button_down)
            dual_key_handled_ = false;
    }

    if (inputs.clock && !dual_key_handled_)
        clock_press_pending_ = true;
    if (inputs.alarm && !dual_key_handled_)
        alarm_press_pending_ = true;

    if (dual_key_handled_)
    {
        clock_press_pending_ = false;
        alarm_press_pending_ = false;
    }
    else if (clock_press_pending_ && !clock_button_down)
    {
        clock_press_pending_ = false;
        alarm_press_pending_ = false;
        requested_state_ = current_state_ == UiState::Plus ? UiState::Normal : UiState::BootOptions;
        state_start_ms_ = now;
    }
    else if (alarm_press_pending_ && !alarm_button_down)
    {
        clock_press_pending_ = false;
        alarm_press_pending_ = false;
        requested_state_ = UI_STATE_ALARM_EDITOR;
        state_start_ms_ = now;
    }
}
