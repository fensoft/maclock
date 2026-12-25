#pragma once

#include "view_types.h"

inline MaclockApp *active_app = nullptr;

#define settings_store (active_app->settingsStore())
#define app_settings (active_app->settings())
#define i2c_bus (active_app->i2cBus())
#define rtc_service (active_app->rtc())
#define weather_service (active_app->weather())
#define input_service (active_app->input())
#define display_service (active_app->display())
#define audio_service (active_app->audio())
#define wifi_service (active_app->wifi())
#define control_panel_service (active_app->controlPanel())
#define mqtt_service (active_app->mqtt())
#define update_service (active_app->updates())
#define alarm_service (active_app->alarms())
#define alarm_view (active_app->alarmView())
#define timer_service (active_app->timer())
#define timer_view (active_app->timerView())
#define datetime_editor (active_app->dateTimeEditor())

inline UiShell ui_shell = {};
inline CalibrationView calibration_view = {};
inline StartupView startup_view = {};
inline LoadingView loading_view = {};
inline BootOptionsView boot_options_view = {};
inline ClockView clock_view = {};
inline DiagnosticsView diagnostics_view = {};
inline WifiSetupView wifi_setup_view = {};
inline MqttNotificationView mqtt_notification_view = {};
#define app_events (*active_app)
inline lv_obj_t *g_cursor = nullptr;
inline lv_timer_t *g_cursor_timer = nullptr;
#define g_boot_brightness (app_settings.boot_brightness)
#define g_date_format (app_settings.date_format)
#define g_temperature_unit (app_settings.temperature_unit)
#define g_face_customization \
    (app_settings.face_customization)
#define g_time_format (app_settings.time_format)
#define g_screensaver_mode (app_settings.screensaver_mode)
#define g_screensaver_delay_index \
    (app_settings.screensaver_delay_index)
#define g_boot_floppy_emulator \
    (app_settings.boot_floppy_emulator)
#define g_night_mode (app_settings.night_mode)
#define g_chime (app_settings.chime)
inline int g_last_saved_encoder = -1;
inline char g_night_start_text[6] = "22:00";
inline char g_night_end_text[6] = "07:00";
inline char g_night_off_text[6] = "23:00";
inline const char *g_night_start_map[] = {
    "-", g_night_start_text, "+", ""};
inline const char *g_night_end_map[] = {
    "-", g_night_end_text, "+", ""};
inline const char *g_night_off_map[] = {
    "-", g_night_off_text, "+", ""};
inline char g_chime_quiet_start_text[6] = "22:00";
inline char g_chime_quiet_end_text[6] = "07:00";
inline const char *g_chime_quiet_start_map[] = {
    "-", g_chime_quiet_start_text, "+", ""};
inline const char *g_chime_quiet_end_map[] = {
    "-", g_chime_quiet_end_text, "+", ""};
inline const char *g_legacy_chime_sound_paths[] = {
    "/quack.mp3", "/startup.mp3", "/floppy.mp3"};
inline char g_chime_sound_path[SOUND_SELECTOR_PATH_MAX] =
    "/quack.mp3";
inline char g_startup_sound_path[SOUND_SELECTOR_PATH_MAX] =
    "/startup.mp3";
inline uint8_t g_startup_sound_volume = 80;
inline char g_floppy_sound_path[SOUND_SELECTOR_PATH_MAX] =
    "/floppy.mp3";
inline uint8_t g_floppy_sound_volume = 60;
inline const char *g_brightness_map[4] = {};
inline const char *g_date_format_map[4] = {
    "DD/MM/YYYY", "MM/DD/YYYY", "YYYY-MM-DD", ""};
inline const uint8_t g_screensaver_delays_minutes[] = {
    1, 5, 10, 30};
inline const char *g_screensaver_delay_map[7] = {};
inline const char *g_night_enabled_map[3] = {};
inline const char *g_night_screen_map[3] = {};
inline const char *g_chime_mode_map[6] = {};
inline const char *g_chime_volume_map[] = {
    "10%", "20%", "40%", "\n",
    "60%", "80%", "100%", ""};
inline const char *g_chime_quiet_map[3] = {};
inline const char *g_wifi_enabled_map[3] = {};

inline EmulatorResult emulator_result = EmulatorResult::Returned;
