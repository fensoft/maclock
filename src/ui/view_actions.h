#pragma once

#include "face_render.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include "runtime_metrics.h"

#include <lvgl.h>
#include "maclock_app.h"
#include "src/draw/lv_image_decoder_private.h"
#include "AudioFileSourceLittleFS.h"
#include "AudioOutputI2S.h"
#include "AudioGeneratorMP3.h"
#include "es8311.h"
#include <RTClib.h>
#include <esp_heap_caps.h>
#include <ESP32Encoder.h>
#include <TFT_eSPI.h>
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/touch_pad.h"
#include "TouchSensor.h"
#include <Wire.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include "project_contract.h"
#include <math.h>
#include "datetime_ui.h"
#include "alarm_ui.h"
#include "timer_ui.h"
#include "touch.h"
#include <Preferences.h>
#include "brightness.h"
#include "loop_budget.h"
#include "localization.h"
#include "regional_settings.h"
#include "selector_list_style.h"
#include "sound_selector.h"
#include "wifi_mode.h"
#include "i2c_bus.h"
#include "rtc_service.h"
#include "emulator_session.h"
#include "weather_service.h"
#include "input_service.h"
#include "audio_service.h"
#include "control_panel.h"
#include "configuration_archive.h"
#include "mqtt_service.h"
#include "settings_store.h"
#include "fensoft_logo.h"

LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_24);
LV_FONT_DECLARE(lv_font_chicago_32);
LV_FONT_DECLARE(lv_font_chicago_48);
LV_FONT_DECLARE(lv_font_chicago_digits_6);
LV_FONT_DECLARE(lv_font_chicago_digits_10);
LV_FONT_DECLARE(lv_font_chicago_digits_40);
LV_FONT_DECLARE(lv_font_chicago_digits_56);
LV_FONT_DECLARE(lv_font_seven_segment_24);
LV_FONT_DECLARE(lv_font_seven_segment_48);
LV_FONT_DECLARE(lv_font_seven_segment_64);
LV_FONT_DECLARE(lv_font_seven_segment_80);
LV_FONT_DECLARE(lv_font_seven_segment_96);

// The event descriptor owns the binding; object user data remains available
// for row indices and other widget-specific values.
inline UiContext &event_context(lv_event_t *event)
{
    return *static_cast<UiContext *>(lv_event_get_user_data(event));
}

// maclock_app.cpp
UiState advance_state(UiState state, uint8_t count = 1);
void request_state(UiContext &ctx, UiState state);
DateTime rtc_now(UiContext &ctx);
ClockRenderSnapshot make_clock_snapshot(UiContext &ctx,
    unsigned long now_ms);
DiagnosticsSnapshot make_diagnostics_snapshot(UiContext &ctx);
bool format_rtc_health(UiContext &ctx, char *text, size_t text_size);
void screen_touch_event(lv_event_t *e);
void calib_set_cross_pos(UiContext &ctx, const lv_point_t &pt);
bool calib_axis_bounds(uint16_t near_a, uint16_t near_b,
                              uint16_t far_a, uint16_t far_b,
                              int near_target, int far_target,
                              int screen_size,
                              uint16_t &edge_min, uint16_t &edge_max);
void apply_boot_brightness(UiContext &ctx, BootBrightness choice, bool save_choice);
uint8_t adjusted_hour(uint8_t hour, int delta);
NightDisplayState night_display_state(UiContext &ctx, const DateTime &current);
void maybe_start_chime(UiContext &ctx, const DateTime &current);

// boot_options_view_datetime.cpp
void boot_datetime_field_event(lv_event_t *event);
void boot_datetime_minus_event(lv_event_t *event);
void boot_datetime_plus_event(lv_event_t *event);

// boot_options_view_events.cpp
void boot_mode_toggle_event(lv_event_t *event);
void boot_start_clock_event(lv_event_t *event);
void boot_start_emulator_event(lv_event_t *event);
void boot_diagnostics_event(lv_event_t *event);
void boot_wifi_setup_event(lv_event_t *event);
void boot_update_primary_event(lv_event_t *event);
void boot_update_refresh_assets_event(lv_event_t *event);
void boot_update_later_event(lv_event_t *event);
void boot_update_ignore_event(lv_event_t *event);
void wifi_setup_back_event(lv_event_t *event);
void boot_exit_event(lv_event_t *event);
void diagnostics_back_event(lv_event_t *event);

// boot_options_view_navigation.cpp
void update_boot_mode_button(UiContext &ctx);
void boot_options_previous_event(lv_event_t *event);
void boot_options_next_event(lv_event_t *event);
void boot_options_section_event(lv_event_t *event);

// boot_options_view_settings.cpp
void set_checked_button(lv_obj_t *matrix, uint32_t selected);
void update_language_selection(UiContext &ctx, bool scroll_to_selected);
void update_clock_face_selection(UiContext &ctx, bool scroll_to_selected);
void update_regional_options_ui(UiContext &ctx);
void update_face_customization_options_ui(UiContext &ctx);
void update_boot_translation_maps(UiContext &ctx);
void update_night_options_ui(UiContext &ctx);
void update_chime_options_ui(UiContext &ctx);
void update_wifi_options_ui(UiContext &ctx);
void language_event(lv_event_t *event);
void date_format_event(lv_event_t *event);
void regional_hour_event(lv_event_t *event);
void regional_temperature_event(lv_event_t *event);
void regional_seconds_event(lv_event_t *event);
void flip_speed_event(lv_event_t *event);
void colon_blink_event(lv_event_t *event);
void continuous_seconds_event(lv_event_t *event);
const char *screensaver_mode_text(ScreensaverMode mode);
void update_screensaver_mode_button(UiContext &ctx, bool scroll_to_selected = false);
void screensaver_event(lv_event_t *event);
void screensaver_delay_event(lv_event_t *event);
void update_screensaver_delay_selection(UiContext &ctx,
    bool scroll_to_selected);
void chime_mode_event(lv_event_t *event);
void chime_sound_changed(
    const char *path, void *user_data);
void chime_volume_event(lv_event_t *event);
void chime_quiet_event(lv_event_t *event);
void chime_quiet_start_event(lv_event_t *event);
void chime_quiet_end_event(lv_event_t *event);
void night_enabled_event(lv_event_t *event);
void night_screen_event(lv_event_t *event);
void night_start_event(lv_event_t *event);
void night_end_event(lv_event_t *event);
void night_off_event(lv_event_t *event);
void wifi_enabled_event(lv_event_t *event);
void boot_brightness_event(lv_event_t *event);

// boot_options_view_widgets.cpp
void style_boot_options_matrix(lv_obj_t *matrix);
lv_obj_t *create_action_button(UiContext &ctx, lv_obj_t *parent,
                                      const char *text,
                                      lv_event_cb_t callback);
lv_obj_t *create_boot_options_page(lv_obj_t *parent);

// clock_view_common.cpp
uint8_t configured_display_hour(UiContext &ctx, uint8_t hour);
const char *configured_meridiem(uint8_t hour);
void format_configured_time(UiContext &ctx,
    const DateTime &current, char *text, size_t text_size);
lv_obj_t *create_clock_face_root(
    lv_obj_t *screen, lv_color_t color);
lv_obj_t *create_clock_face_label(
    lv_obj_t *parent, const lv_font_t *font, lv_color_t color);

// clock_view_custom.cpp
bool custom_face_visible(UiContext &ctx, const char *expression, const ClockRenderSnapshot &snapshot);

// clock_view_screensavers.cpp
unsigned long screensaver_frame_interval(
    ScreensaverMode mode);

// ui_shell.cpp
void update_wifi_setup_status_label(UiContext &ctx,
    const char *status);
void refresh_language_ui(UiContext &ctx);
lv_draw_buf_t *load_png_once(const char *path);
void replace_black_with_red(lv_draw_buf_t *buf);
lv_draw_buf_t *make_plugin_missing_buf(lv_draw_buf_t *src);
void set_image_src(lv_obj_t *img, lv_draw_buf_t *buf, const char *path);
bool littlefs_exists(const char *path);
void format_display_date(UiContext &ctx,
    const DateTime &date, char *text, size_t text_size);
