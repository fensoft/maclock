#include "view_actions.h"

ControlPanelSnapshot MaclockApp::controlPanelSnapshot()
{
    ControlPanelSnapshot snapshot;
    snapshot.settings = settings_;
    snapshot.touchscreen_present = touchscreen_available_;
    snapshot.screensaver_active =
        ui_.clock.screensaver_active;

    int brightness = rotary_menu_active_ ? rotary_brightness_position_ : this->input().encoderPosition();
    if (brightness < 0)
        brightness = 0;
    if (brightness > kBrightnessMax)
        brightness = kBrightnessMax;
    snapshot.brightness = static_cast<uint8_t>(brightness);
    strlcpy(
        snapshot.startup_sound,
        SoundSelector::resolvePath(
            ui_.startup_sound_path, "/startup.mp3"),
        sizeof(snapshot.startup_sound));
    snapshot.startup_volume = ui_.startup_sound_volume;
    strlcpy(
        snapshot.floppy_sound,
        SoundSelector::resolvePath(
            ui_.floppy_sound_path, "/floppy.mp3"),
        sizeof(snapshot.floppy_sound));
    snapshot.floppy_volume = ui_.floppy_sound_volume;
    strlcpy(
        snapshot.chime_sound,
        SoundSelector::resolvePath(
            ui_.chime_sound_path, "/quack.mp3"),
        sizeof(snapshot.chime_sound));

    for (size_t i = 0;
         i < kControlPanelAlarmCount && i < kAlarmCount;
         ++i)
    {
        const AlarmSettings alarm =
            this->alarms().settings(i);
        snapshot.alarms[i].enabled = alarm.enabled;
        snapshot.alarms[i].hour = alarm.hour;
        snapshot.alarms[i].minute = alarm.minute;
        snapshot.alarms[i].weekdays = alarm.weekdays;
        snapshot.alarms[i].volume = alarm.volume;
        snapshot.alarms[i].one_time =
            alarm.one_time != 0;
        snapshot.alarms[i].gradual_volume =
            alarm.gradual_volume != 0;
        snapshot.alarms[i].sunrise =
            alarm.sunrise != 0;
        strlcpy(
            snapshot.alarms[i].label,
            alarm.label,
            sizeof(snapshot.alarms[i].label));
        strlcpy(
            snapshot.alarms[i].sound,
            this->alarms().soundPath(i),
            sizeof(snapshot.alarms[i].sound));
    }
    UpcomingAlarm upcoming;
    if (this->alarms().upcoming(rtc_now(ui_), upcoming))
    {
        snapshot.upcoming_alarm.valid = true;
        snapshot.upcoming_alarm.snoozed =
            upcoming.snoozed;
        snapshot.upcoming_alarm.one_time =
            upcoming.one_time;
        snapshot.upcoming_alarm.index =
            static_cast<uint8_t>(upcoming.index);
        snapshot.upcoming_alarm.day_offset =
            upcoming.day_offset;
        snapshot.upcoming_alarm.weekday =
            upcoming.weekday;
        snapshot.upcoming_alarm.hour = upcoming.hour;
        snapshot.upcoming_alarm.minute = upcoming.minute;
        strlcpy(
            snapshot.upcoming_alarm.label,
            upcoming.label,
            sizeof(snapshot.upcoming_alarm.label));
    }

    const auto now = millis();
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        auto &slot = snapshot.timers[i];
        slot.active = timer_service_.active(i);
        slot.paused = timer_service_.paused(i);
        slot.minutes = timer_service_.selectedMinutes(i);
        slot.remaining_seconds = timer_service_.remainingSeconds(now, i);
        slot.volume = timer_service_.volumeIndex(i);
        strlcpy(slot.label, timer_service_.label(i), sizeof(slot.label));
        strlcpy(slot.sound, timer_service_.soundPath(i), sizeof(slot.sound));
    }
    const WifiModeSnapshot wifi = this->wifi().snapshot();
    strlcpy(
        snapshot.location.city,
        wifi.city,
        sizeof(snapshot.location.city));
    strlcpy(
        snapshot.location.country,
        wifi.country,
        sizeof(snapshot.location.country));
    strlcpy(
        snapshot.location.resolved,
        wifi.location,
        sizeof(snapshot.location.resolved));
    strlcpy(
        snapshot.location.timezone,
        wifi.timezone,
        sizeof(snapshot.location.timezone));
    snapshot.update = this->updates().snapshot();
    snapshot.mqtt = this->mqtt().snapshot();
    return snapshot;
}

ControlPanelConfiguration
MaclockApp::controlPanelConfiguration()
{
    const ControlPanelSnapshot snapshot =
        controlPanelSnapshot();
    ControlPanelConfiguration configuration;
    configuration.settings = snapshot.settings;
    configuration.brightness = snapshot.brightness;
    strlcpy(
        configuration.startup_sound,
        ui_.startup_sound_path,
        sizeof(configuration.startup_sound));
    configuration.startup_volume =
        snapshot.startup_volume;
    strlcpy(
        configuration.floppy_sound,
        ui_.floppy_sound_path,
        sizeof(configuration.floppy_sound));
    configuration.floppy_volume =
        snapshot.floppy_volume;
    strlcpy(
        configuration.chime_sound,
        ui_.chime_sound_path,
        sizeof(configuration.chime_sound));
    memcpy(
        configuration.alarms, snapshot.alarms,
        sizeof(configuration.alarms));
    // Snapshots report playable sounds. Backups and rollback journals
    // must keep the actual preferences even while stock files are absent.
    for (size_t i = 0; i < kControlPanelAlarmCount && i < kAlarmCount; ++i)
        strlcpy(configuration.alarms[i].sound, alarms().soundPreference(i),
                sizeof(configuration.alarms[i].sound));
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        auto &slot = configuration.timers[i];
        slot = snapshot.timers[i];
        strlcpy(slot.sound, timer().soundPreference(i), sizeof(slot.sound));
        slot.active = false;
        slot.paused = false;
        slot.remaining_seconds = 0;
    }
    configuration.mqtt.present = true;
    configuration.mqtt.settings = snapshot.mqtt.settings;
    configuration.mqtt.password_set = snapshot.mqtt.password_set;
    configuration.mqtt.quiet = snapshot.mqtt.do_not_disturb;
    configuration.mqtt.volume = snapshot.mqtt.sound_volume;
    strlcpy(configuration.mqtt.sound, snapshot.mqtt.sound, sizeof(configuration.mqtt.sound));
    configuration.wifi = this->wifi().backupSettings();
    configuration.touch = touch_calibration();
    return configuration;
}

bool MaclockApp::applyControlConfiguration(
    const ControlPanelConfiguration &configuration,
    bool &network_changed)
{
    network_changed = false;
    if (configuration.settings.language >=
            UI_LANGUAGE_COUNT ||
        configuration.settings.date_format >=
            UI_DATE_FORMAT_COUNT ||
        configuration.settings.temperature_unit >=
            UI_TEMPERATURE_UNIT_COUNT ||
        static_cast<uint8_t>(
            configuration.settings.boot_brightness) >
            static_cast<uint8_t>(
                BootBrightness::Highest) ||
        configuration.brightness > kBrightnessMax)
    {
        return false;
    }

    // Restore can replace JSON and images without changing the selected ID.
    lv_image_cache_drop(nullptr);
    ui_.clock.custom_loaded_name[0] = '\0';
    ui_.clock.custom_last_refresh_ms = 0;
    if (!applyControlAppearance(
            configuration.settings.language,
            configuration.brightness,
            configuration.settings.face_customization,
            configuration.settings.time_format,
            configuration.settings.custom_clock_face,
            configuration.settings.loading_screen) ||
        !applyControlScreensaver(
            configuration.settings.screensaver_mode,
            configuration.settings.screensaver_delay_index,
            false, &configuration.settings.saver_scene) ||
        !applyControlNightMode(
            configuration.settings.night_mode) ||
        !applyControlChime(
            configuration.settings.chime,
            configuration.chime_sound) ||
        !applyControlSystemSounds(
            configuration.startup_sound,
            configuration.startup_volume,
            configuration.floppy_sound,
            configuration.floppy_volume))
    {
        return false;
    }

    for (size_t i = 0; i < kTimerCount; ++i)
    {
        const auto &slot = configuration.timers[i];
        if (!timer().configure(slot.minutes, slot.sound, slot.volume, i, slot.label))
            return false;
    }

    settings_.date_format =
        configuration.settings.date_format;
    settings_.temperature_unit =
        configuration.settings.temperature_unit;
    settings_.boot_brightness =
        configuration.settings.boot_brightness;
    settings_.boot_floppy_emulator =
        configuration.settings.boot_floppy_emulator;
    if (!this->settingsStore().saveDateFormat(settings_.date_format) ||
        !this->settingsStore().saveTemperatureUnit(settings_.temperature_unit) ||
        !this->settingsStore().saveBootBrightness(settings_.boot_brightness) ||
        !this->settingsStore().saveBootMode(settings_.boot_floppy_emulator))
        return false;
    this->dateTimeEditor().setDateFormat(settings_.date_format);
    set_checked_button(
        ui_.boot.brightness_options,
        static_cast<uint8_t>(
            settings_.boot_brightness));
    update_regional_options_ui(ui_);

    this->alarms().clearPending();
    for (size_t index = 0;
         index < kControlPanelAlarmCount; ++index)
    {
        if (!applyControlAlarm(
                index, configuration.alarms[index]))
        {
            return false;
        }
    }

    if (!this->mqtt().restore(configuration.mqtt) ||
        !touch_restore_calibration(configuration.touch) ||
        !this->wifi().restoreSettings(
            configuration.wifi, network_changed))
    {
        return false;
    }

    update_wifi_options_ui(ui_);
    if (current_state_ == UiState::AlarmEditor)
    {
        this->alarmView().enter(rtc_now(ui_));
        this->alarmView().showEditor();
    }
    if (current_state_ == UiState::TimerEditor)
    {
        this->timerView().enter(millis());
        this->timerView().show(millis());
    }
    lv_timer_handler();
    return true;
}

bool MaclockApp::applyControlAppearance(
    UiLanguage language,
    uint8_t brightness,
    const FaceCustomizationSettings &face_customization,
    const TimeFormatSettings &time_format,
    const char *custom_clock_face,
    const char *loading_screen)
{
    if (language >= UI_LANGUAGE_COUNT ||
        static_cast<uint8_t>(time_format.hour_format) >=
            static_cast<uint8_t>(HourFormat::Count) ||
        static_cast<uint8_t>(face_customization.flip_speed) >=
            static_cast<uint8_t>(
                FlipAnimationSpeed::Count) ||
        brightness > kBrightnessMax)
    {
        return false;
    }

    const bool language_changed =
        settings_.language != language;
    const bool time_format_changed =
        settings_.time_format.hour_format != time_format.hour_format ||
        settings_.time_format.show_seconds != time_format.show_seconds;
    if (!this->settingsStore().saveFaceCustomization(face_customization) ||
        !this->settingsStore().saveTimeFormat(time_format))
        return false;
    settings_.language = language;
    settings_.face_customization = face_customization;
    settings_.time_format = time_format;
    strlcpy(
        settings_.custom_clock_face,
        custom_clock_face ? custom_clock_face : "",
        sizeof(settings_.custom_clock_face));
    strlcpy(
        settings_.loading_screen,
        loading_screen ? loading_screen : "",
        sizeof(settings_.loading_screen));
    if (!this->settingsStore().saveLanguage(language) ||
        !this->settingsStore().saveCustomClockFace(settings_.custom_clock_face) ||
        !this->settingsStore().saveLoadingScreen(settings_.loading_screen) ||
        !this->settingsStore().saveBrightness(brightness))
        return false;
    if (rotary_menu_active_) rotary_brightness_position_ = brightness;
    else this->input().setEncoderPosition(brightness);
    ui_.last_saved_encoder = brightness;
    last_encoder_save_ms_ = millis();
    update_clock_face_selection(ui_, false);
    update_face_customization_options_ui(ui_);
    update_regional_options_ui(ui_);
    if (language_changed)
    {
        localization_set_language(language);
        refresh_language_ui(ui_);
    }

    if (current_state_ == UiState::Normal)
    {
        if (time_format_changed)
            ui_.clock.hideCustomFace();
        ui_.clock.last_second = -1;
        const ClockRenderSnapshot snapshot =
            make_clock_snapshot(ui_, millis());
        ui_.clock.show(snapshot);
        ui_.clock.update(snapshot);
    }
    return true;
}

bool MaclockApp::applyControlScreensaver(
    ScreensaverMode mode, uint8_t delay_index,
    bool launch_now, const SaverScene *scene)
{
    if (static_cast<uint8_t>(mode) >=
            static_cast<uint8_t>(
                ScreensaverMode::Count) ||
        delay_index >= kScreensaverDelayCount ||
        (launch_now && mode == ScreensaverMode::Off) ||
        (launch_now &&
         (current_state_ == UiState::AlarmRinging ||
          current_state_ == UiState::TimerFinished ||
          current_state_ == UiState::Emulator)))
    {
        return false;
    }

    if (scene)
    {
        if (!settingsStore().saveSaverScene(*scene))
            return false;
        settings_.saver_scene = *scene;
        if (ui_.clock.screensaver_active &&
            ui_.clock.screensaver_active_mode == ScreensaverMode::Studio)
            ui_.clock.activateScreensaverMode(ScreensaverMode::Studio, true);
    }

    if (launch_now)
    {
        screensaver_preview_mode_ = mode;
        screensaver_launch_pending_ = true;
        if (current_state_ != UiState::Normal)
            requestState(UiState::Normal);
    }
    else
    {
        settings_.screensaver_mode = mode;
        settings_.screensaver_delay_index = delay_index;
        if (!this->settingsStore().saveScreensaverMode(mode) ||
            !this->settingsStore().saveScreensaverDelay(delay_index))
            return false;
        update_screensaver_mode_button(ui_);
        update_screensaver_delay_selection(ui_, false);
    }
    return true;
}

bool MaclockApp::applyControlAlarm(
    size_t index, const ControlPanelAlarm &alarm)
{
    if (index >= kAlarmCount ||
        alarm.volume >= kAudioVolumeLevelCount)
        return false;

    AlarmSettings settings;
    settings.enabled = alarm.enabled ? 1 : 0;
    settings.hour = alarm.hour;
    settings.minute = alarm.minute;
    settings.weekdays = alarm.weekdays;
    settings.sound = 0;
    settings.volume = alarm.volume;
    settings.one_time = alarm.one_time ? 1 : 0;
    settings.gradual_volume =
        alarm.gradual_volume ? 1 : 0;
    settings.sunrise = alarm.sunrise ? 1 : 0;
    strlcpy(
        settings.label,
        alarm.label,
        sizeof(settings.label));
    const bool configured = this->alarms().configure(
        index, settings, alarm.sound);
    if (configured &&
        current_state_ == UiState::AlarmEditor)
    {
        this->alarmView().enter(rtc_now(ui_));
        this->alarmView().showEditor();
        lv_timer_handler();
    }
    return configured;
}

bool MaclockApp::applyControlTimer(
    size_t index, const ControlPanelTimer &timer,
    bool start, bool cancel, bool set_label)
{
    if (!this->timer().configure(
            timer.minutes, timer.sound, timer.volume, index, set_label ? timer.label : nullptr))
    {
        return false;
    }
    if (cancel)
        this->timer().cancel(index);
    else if (start)
        this->timer().start(timer.minutes, index);
    if (current_state_ == UiState::TimerEditor)
    {
        this->timerView().enter(millis());
        this->timerView().show(millis());
        lv_timer_handler();
    }
    return true;
}

bool MaclockApp::applyControlNightMode(
    const NightModeSettings &night_mode)
{
    if (night_mode.start_hour >= 24 ||
        night_mode.end_hour >= 24 ||
        night_mode.screen_off_hour >= 24)
    {
        return false;
    }
    settings_.night_mode = night_mode;
    if (!this->settingsStore().saveNightMode(night_mode))
        return false;
    update_night_options_ui(ui_);
    last_night_check_ms_ = 0;
    return true;
}

bool MaclockApp::applyControlChime(
    const ChimeSettings &chime,
    const char *sound_path)
{
    if (static_cast<uint8_t>(chime.mode) >=
            static_cast<uint8_t>(ChimeMode::Count) ||
        chime.volume >= kAudioVolumeLevelCount ||
        chime.quiet_start_hour >= 24 ||
        chime.quiet_end_hour >= 24 ||
        !sound_path || !sound_path[0])
    {
        return false;
    }

    settings_.chime = chime;
    strlcpy(
        ui_.chime_sound_path,
        SoundSelector::preferencePath(
            sound_path, "/quack.mp3"),
        sizeof(ui_.chime_sound_path));
    if (!this->settingsStore().saveChime(settings_.chime, ui_.chime_sound_path))
        return false;
    update_chime_options_ui(ui_);
    return true;
}

bool MaclockApp::applyControlSystemSounds(
    const char *startup_path, uint8_t startup_volume,
    const char *floppy_path, uint8_t floppy_volume)
{
    if (!startup_path || !startup_path[0] ||
        !floppy_path || !floppy_path[0] ||
        !audio_volume_is_level(startup_volume) ||
        !audio_volume_is_level(floppy_volume))
    {
        return false;
    }
    strlcpy(
        ui_.startup_sound_path,
        SoundSelector::preferencePath(
            startup_path, "/startup.mp3"),
        sizeof(ui_.startup_sound_path));
    strlcpy(
        ui_.floppy_sound_path,
        SoundSelector::preferencePath(
            floppy_path, "/floppy.mp3"),
        sizeof(ui_.floppy_sound_path));
    ui_.startup_sound_volume = startup_volume;
    ui_.floppy_sound_volume = floppy_volume;
    return this->settingsStore().saveSystemSounds(
        ui_.startup_sound_path, ui_.startup_sound_volume,
        ui_.floppy_sound_path, ui_.floppy_sound_volume);
}

bool MaclockApp::applyControlLocation(
    const char *city, const char *country)
{
    return this->wifi().setLocation(city, country);
}

bool MaclockApp::previewControlSound(
    const char *sound_path, uint8_t volume)
{
    if (current_state_ == UiState::AlarmRinging ||
        current_state_ == UiState::TimerFinished ||
        !sound_path || !sound_path[0] ||
        !audio_volume_is_level(volume))
        return false;

    strlcpy(
        control_preview_sound_,
        sound_path,
        sizeof(control_preview_sound_));
    control_preview_volume_ = volume;
    control_preview_due_ms_ = millis() + 200;
    control_preview_pending_ = true;
    return true;
}

void MaclockApp::refreshRotatedFace()
{
    if (current_state_ == UiState::Normal && !ui_.clock.screensaver_active)
        ui_.clock.showCustomFace(make_clock_snapshot(ui_, millis()));
}

void MaclockApp::clockProjectCommitted(const char *name)
{
    // A project swap can replace multiple cached paths, even for inactive faces.
    lv_image_cache_drop(nullptr);
    if (strcmp(ui_.clock.custom_loaded_name, name)) return;
    ui_.clock.custom_loaded_name[0] = '\0';
    ui_.clock.custom_loaded = false;
    if (current_state_ == UiState::Normal && !ui_.clock.screensaver_active)
        ui_.clock.showCustomFace(make_clock_snapshot(ui_, millis()));
}

bool MaclockApp::moveLoadingSelection(const char *from, const char *to)
{
    if (strcmp(settings_.loading_screen, from)) return true;
    if (strlen(to) >= sizeof(settings_.loading_screen) || !this->settingsStore().saveLoadingScreen(to))
        return false;
    strlcpy(settings_.loading_screen, to, sizeof(settings_.loading_screen));
    return true;
}

bool MaclockApp::previewControlLoadingScreen(const char *screen)
{
    if (current_state_ != UiState::Normal || !screen || !screen[0])
        return false;
    ui_.loading.setPreviewScreen(screen);
    requestState(UiState::BootPlugins);
    return true;
}

bool MaclockApp::acquirePlayback()
{
    if (!network_transfer_depth_)
    {
        if (!this->audio().suspendTask())
            return false;
        control_preview_pending_ = false;
        this->audio().stop();
    }
    ++network_transfer_depth_;
    return true;
}

bool MaclockApp::beginControlPanelNetworkTransfer()
{
    if (integrationBusy() || this->controlPanel().backgroundNetworkActive() || !acquirePlayback())
        return false;
    if (network_transfer_depth_ == 1 && !hal_.isLocal())
        this->display().stopAudioOutput();
    return true;
}

void MaclockApp::serviceTransferSlice(uint32_t now)
{
    // Called only by foreground transfers on the Arduino loop. Do not start
    // another HTTP request, switch owners or present alerts inside a callback.
    hal_.pump();
    this->timer().update(now);
    if (now - last_alarm_check_ms_ >= 250)
    {
        last_alarm_check_ms_ = now;
        const DateTime time = rtc_now(ui_);
        if (this->rtc().valid()) this->alarms().poll(time, now);
    }
    if (current_state_ == UiState::Normal && !ui_.clock.screensaver_active &&
        now - ui_.clock.last_update_ms >= 100)
    {
        ui_.clock.update(make_clock_snapshot(ui_, now));
        ui_.clock.last_update_ms = now;
    }
    lv_timer_handler();
    yield();
}

void MaclockApp::endControlPanelNetworkTransfer()
{
    if (!network_transfer_depth_ || --network_transfer_depth_ != 0)
        return;
    if (!hal_.isLocal())
        this->display().startAudioOutput();
    this->audio().resumeTask();
    // stop() clears the decoder's completion edge, so an interrupted
    // alert will not loop again by itself.
    if (current_state_ == UiState::AlarmRinging && active_alarm_index_ >= 0)
        this->audio().play(this->alarms().soundPath(active_alarm_index_), active_alarm_volume_);
    else if (current_state_ == UiState::TimerFinished)
        this->audio().play(this->timer().finishedSound(), this->timer().finishedVolume());
}

void MaclockApp::showControlPanelDownload(
    const char *message, uint8_t progress)
{
    if (!ui_.shell.boot || !ui_.shell.boot_message ||
        !ui_.shell.boot_progress)
        return;

    ui_.shell.hideAll();
    lv_obj_clear_flag(
        ui_.shell.background, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_.shell.boot, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(
        ui_.shell.boot_progress, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(
        ui_.shell.corners, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(ui_.shell.boot_message, 188, 30);
    lv_obj_set_pos(ui_.shell.boot_message, 68, 20);
    lv_label_set_long_mode(
        ui_.shell.boot_message, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(
        ui_.shell.boot_message, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(
        ui_.shell.boot_message,
        message ? tr(message) : "");
    lv_bar_set_value(
        ui_.shell.boot_progress,
        progress > 100 ? 100 : progress,
        LV_ANIM_OFF);
    lv_timer_handler();
}

void MaclockApp::hideControlPanelDownload()
{
    if (ui_.shell.boot_progress)
        lv_obj_add_flag(
            ui_.shell.boot_progress, LV_OBJ_FLAG_HIDDEN);
    if (ui_.shell.boot_message)
    {
        lv_obj_set_size(ui_.shell.boot_message, 188, 24);
        lv_obj_set_pos(ui_.shell.boot_message, 68, 25);
        lv_label_set_long_mode(
            ui_.shell.boot_message, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_align(
            ui_.shell.boot_message, LV_TEXT_ALIGN_LEFT, 0);
    }
    ui_.shell.updateBootMessage();
    lv_timer_handler();
}

bool MaclockApp::requestControlUpdateCheck()
{
    return this->updates().requestCheck();
}

bool MaclockApp::requestControlUpdateInstall()
{
    const bool started_guard =
        !update_network_guard_active_;
    if (started_guard)
    {
        if (!beginControlPanelNetworkTransfer())
            return false;
        update_network_guard_active_ = true;
    }
    const bool requested =
        this->updates().requestInstall();
    if (!requested && started_guard)
    {
        endControlPanelNetworkTransfer();
        update_network_guard_active_ = false;
    }
    return requested;
}

bool MaclockApp::requestAssetRefresh()
{
    const bool started_guard = !update_network_guard_active_;
    if (started_guard)
    {
        if (!beginControlPanelNetworkTransfer())
            return false;
        update_network_guard_active_ = true;
    }
    const bool requested = this->updates().requestAssetRefresh();
    if (!requested && started_guard)
    {
        endControlPanelNetworkTransfer();
        update_network_guard_active_ = false;
    }
    return requested;
}

void MaclockApp::dismissControlUpdate(bool ignore_version)
{
    this->updates().dismiss(ignore_version);
}

bool MaclockApp::beginControlFirmwareUpload(
    const char *filename)
{
    if (update_network_guard_active_ || !beginControlPanelNetworkTransfer())
        return false;
    if (!this->updates().beginManualFirmware(filename))
    {
        endControlPanelNetworkTransfer();
        return false;
    }
    // tick releases this on every terminal path, including a disconnect.
    update_network_guard_active_ = true;
    return true;
}

bool MaclockApp::writeControlFirmwareUpload(
    const uint8_t *data, size_t length)
{
    return this->updates().writeManualFirmware(data, length);
}

bool MaclockApp::finishControlFirmwareUpload()
{
    return this->updates().finishManualFirmware();
}

void MaclockApp::abortControlFirmwareUpload()
{
    this->updates().abortManualFirmware();
}

bool MaclockApp::rebootAfterControlUpdate()
{
    return this->updates().reboot();
}

bool MaclockApp::applyControlMqtt(
    const MqttSettings &settings,
    const char *new_password,
    bool clear_password)
{
    return this->mqtt().configure(
        settings, new_password, clear_password);
}

bool MaclockApp::playMqttSound(
    const char *path, uint8_t volume)
{
    this->audio().stop();
    return this->audio().play(path, volume);
}

void MaclockApp::setMqttBacklight(uint8_t level)
{
    if (level > kBrightnessMax)
        return;
    this->settingsStore().saveBrightness(level);
    if (rotary_menu_active_) rotary_brightness_position_ = level;
    else this->input().setEncoderPosition(level);
    ui_.last_saved_encoder = level;
    last_encoder_save_ms_ = millis();
    setBacklight(brightness_to_pwm(level));
}

void MaclockApp::stopMqttSound()
{
    this->audio().stop();
}

bool MaclockApp::controlMqttTimer(bool start)
{
    if (start)
        this->timer().start(this->timer().selectedMinutes());
    else
        this->timer().cancel();
    return true;
}

bool MaclockApp::setMqttScreensaver(
    uint8_t mode, bool launch)
{
    if (mode >= static_cast<uint8_t>(ScreensaverMode::Count))
        return false;
    return applyControlScreensaver(
        static_cast<ScreensaverMode>(mode),
        settings_.screensaver_delay_index,
        launch);
}

void MaclockApp::rebootMqttDevice()
{
#ifndef MACLOCK_LOCAL
    delay(100);
    ESP.restart();
#endif
}

bool MaclockApp::mqttTimerActive() const
{
    return timer_service_.active();
}

void MaclockApp::showMqttMessage(const MqttMessage &message)
{
    if (current_state_ == UI_STATE_NORMAL &&
        ui_.clock.screensaver_active)
    {
        ui_.clock.screensaver_active = false;
        const ClockRenderSnapshot snapshot =
            make_clock_snapshot(ui_, millis());
        ui_.clock.show(snapshot);
        ui_.clock.update(snapshot);
    }
    full_brightness_until_ms_ = millis() + 2000;
    ui_.notification.show(message);
}

void MaclockApp::hideMqttMessage()
{
    ui_.notification.hide();
}
