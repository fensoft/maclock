#pragma once

#include "view_types.h"

class MaclockApp;

// All mutable view state belongs to one application. LVGL and the board
// support one active display owner; only callback code needs the binding.
struct UiContext
{
    UiContext(MaclockApp &owner, AppSettings &config) : app(owner), settings(config) {}
    UiContext(const UiContext &) = delete;
    UiContext &operator=(const UiContext &) = delete;
    ~UiContext() { if (bound_ == this) bound_ = nullptr; }

    void bind() { bound_ = this; }
    static UiContext &current() { return *bound_; }

    MaclockApp &app;
    AppSettings &settings;

    UiShell shell = {};
    CalibrationView calibration = {};
    StartupView startup = {};
    LoadingView loading = {};
    BootOptionsView boot = {};
    ClockView clock = {};
    DiagnosticsView diagnostics = {};
    WifiSetupView wifi_setup = {};
    MqttNotificationView notification = {};
    lv_obj_t *cursor = nullptr;
    lv_timer_t *cursor_timer = nullptr;
    int last_saved_encoder = -1;
    char night_start_text[6] = "22:00";
    char night_end_text[6] = "07:00";
    char night_off_text[6] = "23:00";
    const char *night_start_map[4] = {
        "-", night_start_text, "+", ""};
    const char *night_end_map[4] = {
        "-", night_end_text, "+", ""};
    const char *night_off_map[4] = {
        "-", night_off_text, "+", ""};
    char chime_quiet_start_text[6] = "22:00";
    char chime_quiet_end_text[6] = "07:00";
    const char *chime_quiet_start_map[4] = {
        "-", chime_quiet_start_text, "+", ""};
    const char *chime_quiet_end_map[4] = {
        "-", chime_quiet_end_text, "+", ""};
    const char *legacy_chime_sound_paths[3] = {
        "/quack.mp3", "/startup.mp3", "/floppy.mp3"};
    char chime_sound_path[SOUND_SELECTOR_PATH_MAX] =
        "/quack.mp3";
    char startup_sound_path[SOUND_SELECTOR_PATH_MAX] =
        "/startup.mp3";
    uint8_t startup_sound_volume = 80;
    char floppy_sound_path[SOUND_SELECTOR_PATH_MAX] =
        "/floppy.mp3";
    uint8_t floppy_sound_volume = 60;
    const char *brightness_map[4] = {};
    const char *date_format_map[4] = {
        "DD/MM/YYYY", "MM/DD/YYYY", "YYYY-MM-DD", ""};
    const uint8_t screensaver_delays_minutes[4] = {
        1, 5, 10, 30};
    const char *screensaver_delay_map[7] = {};
    const char *night_enabled_map[3] = {};
    const char *night_screen_map[3] = {};
    const char *chime_mode_map[6] = {};
    const char *chime_volume_map[8] = {
        "10%", "20%", "40%", "\n",
        "60%", "80%", "100%", ""};
    const char *chime_quiet_map[3] = {};
    const char *wifi_enabled_map[3] = {};

    EmulatorResult emulator_result = EmulatorResult::Returned;

private:
    static inline UiContext *bound_ = nullptr;
};
