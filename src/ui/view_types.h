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

static constexpr size_t k_plugin_max = 4;

class UiShell
{
public:
    void init();
    void hideAll();
    void updateMenuTitles();
    void updateBootMessage();
    void applyMacintoshAppearance(bool macos8);
    void releaseMacOS8Assets();

    lv_obj_t *background;
    lv_obj_t *corners;
    lv_obj_t *disk_missing_1;
    lv_obj_t *disk_missing_2;
    lv_obj_t *boot;
    lv_obj_t *boot_message;
    lv_obj_t *boot_progress;
    lv_obj_t *menu;
    lv_obj_t *menu_titles;
    lv_obj_t *menu_right;
    lv_obj_t *icon;
    lv_obj_t *clock;
    lv_obj_t *clock_label;
    lv_obj_t *time;
    lv_obj_t *time_meridiem;
    lv_obj_t *date;
    lv_obj_t *temp;
    lv_obj_t *gauge_icon;
    lv_obj_t *gauge_line;
    lv_obj_t *gauge_box;
    lv_obj_t *alarm_indicator;
    lv_obj_t *white_bar;
    lv_obj_t *black_line;
    lv_obj_t *plugin_icons[k_plugin_max];

    lv_draw_buf_t *background_buf;
    lv_draw_buf_t *corners_buf;
    lv_draw_buf_t *disk_missing_1_buf;
    lv_draw_buf_t *disk_missing_2_buf;
    lv_draw_buf_t *boot_buf;
    lv_draw_buf_t *menu_buf;
    lv_draw_buf_t *menu_right_buf;
    lv_draw_buf_t *icon_buf;
    lv_draw_buf_t *clock_buf;
    lv_draw_buf_t *alarm_indicator_buf;
    lv_draw_buf_t *plugin_buf;
    lv_draw_buf_t *plugin_missing_buf;
    lv_draw_buf_t *macos8_background_buf;
    lv_draw_buf_t *macos8_corners_buf;
    lv_draw_buf_t *macos8_menu_buf;
    lv_draw_buf_t *macos8_floppy_buf;
    lv_draw_buf_t *macos8_clock_buf;
    lv_draw_buf_t *macos8_alarm_buf;
    bool macos8_assets_loaded;
};

class CalibrationView
{
public:
    lv_obj_t *label;
    lv_obj_t *cross;
    int step = 0;
    bool wait_release = false;
    uint16_t raw_x[4] = {};
    uint16_t raw_y[4] = {};
    uint32_t sum_x = 0;
    uint32_t sum_y = 0;
    uint16_t sample_count = 0;
    lv_point_t targets[4] = {};
};

class StartupView
{
public:
    bool use_legacy = true;
    uint8_t plugin_count = 0;
    uint8_t plugin_reveal = 0;
    unsigned long next_reveal_ms = 0;
    lv_draw_buf_t *plugin_buffers[k_plugin_max] = {};
};

class LoadingView
{
public:
    bool begin(uint32_t now);
    void setPreviewScreen(const char *screen);
    void show(uint32_t now);
    bool finished(uint32_t now) const;
    const char *soundPath() const { return sound_path; }
    uint8_t soundVolume() const { return sound_volume; }
    void clear();

private:
    static constexpr size_t kMaxObjects = 64;
    static constexpr size_t kMaxModules = 4;
    lv_obj_t *root = nullptr;
    lv_obj_t *modules[kMaxModules] = {};
    lv_draw_buf_t *buffers[kMaxObjects] = {};
    lv_point_precise_t line_points[kMaxObjects][2] = {};
    char sound_path[SOUND_SELECTOR_PATH_MAX] = "";
    uint8_t sound_volume = 0;
    char preview_screen[AppSettings::kLoadingScreenNameMax] = "";
    uint8_t module_count = 0;
    uint8_t module_reveal = 0;
    uint32_t next_reveal_ms = 0;
    uint32_t started_ms = 0;
};

enum BootOptionsPage
{
    BOOT_OPTIONS_HOME,
    BOOT_OPTIONS_LANGUAGE,
    BOOT_OPTIONS_REGIONAL,
    BOOT_OPTIONS_DATETIME,
    BOOT_OPTIONS_CLOCK_FACE,
    BOOT_OPTIONS_FACE_SETTINGS,
    BOOT_OPTIONS_SCREENSAVER,
    BOOT_OPTIONS_NIGHT_SCHEDULE,
    BOOT_OPTIONS_NIGHT_SCREEN,
    BOOT_OPTIONS_CHIME,
    BOOT_OPTIONS_CHIME_SOUND,
    BOOT_OPTIONS_CHIME_VOLUME,
    BOOT_OPTIONS_CHIME_QUIET,
    BOOT_OPTIONS_START,
    BOOT_OPTIONS_PREFERENCES,
    BOOT_OPTIONS_WIFI,
    BOOT_OPTIONS_TOOLS,
    BOOT_OPTIONS_UPDATE,
    BOOT_OPTIONS_ABOUT,
    BOOT_OPTIONS_PAGE_COUNT
};

enum BootOptionsSection : uint8_t
{
    BOOT_OPTIONS_SECTION_GENERAL,
    BOOT_OPTIONS_SECTION_DISPLAY,
    BOOT_OPTIONS_SECTION_SOUND,
    BOOT_OPTIONS_SECTION_SYSTEM,
    BOOT_OPTIONS_SECTION_COUNT
};

enum BootDateTimeField : uint8_t
{
    BOOT_DATETIME_HOUR,
    BOOT_DATETIME_MINUTE,
    BOOT_DATETIME_SECOND,
    BOOT_DATETIME_DAY,
    BOOT_DATETIME_MONTH,
    BOOT_DATETIME_YEAR,
    BOOT_DATETIME_FIELD_COUNT
};

static constexpr size_t kFilesystemClockFaceMax = 32;

class BootOptionsView
{
public:
    void init(lv_obj_t *screen);
    void show();
    void setPage(BootOptionsPage page);
    void refreshDateTime();
    void refreshUpdate();
    void tick(uint32_t now);
    BootOptionsPage page = BOOT_OPTIONS_HOME;
    BootOptionsPage page_on_show = BOOT_OPTIONS_HOME;
    bool standalone_update_prompt = false;
    bool clock_armed = false;

    lv_obj_t *panel;
    lv_obj_t *title_bar;
    lv_obj_t *title;
    lv_obj_t *title_close;
    lv_obj_t *title_zoom;
    lv_obj_t *pages[BOOT_OPTIONS_PAGE_COUNT];
    lv_obj_t *section_labels[BOOT_OPTIONS_SECTION_COUNT];
    lv_obj_t *home_calibration_label;
    lv_obj_t *brightness_options;
    lv_obj_t *language_options;
    lv_obj_t *language_items[UI_LANGUAGE_COUNT];
    lv_obj_t *date_format_options;
    lv_obj_t *regional_hour_button;
    lv_obj_t *regional_hour_label;
    lv_obj_t *regional_temperature_button;
    lv_obj_t *regional_temperature_label;
    lv_obj_t *regional_seconds_button;
    lv_obj_t *regional_seconds_label;
    lv_obj_t *datetime_fields;
    lv_obj_t *datetime_minus;
    lv_obj_t *datetime_plus;
    char datetime_text[BOOT_DATETIME_FIELD_COUNT][24];
    const char *datetime_map[8];
    BootDateTimeField datetime_field_order[BOOT_DATETIME_FIELD_COUNT];
    BootDateTimeField datetime_selected = BOOT_DATETIME_HOUR;
    uint32_t datetime_last_refresh_ms = 0;
    lv_obj_t *clock_face_options;
    lv_obj_t *clock_face_items[kFilesystemClockFaceMax] = {};
    char clock_face_names[kFilesystemClockFaceMax][AppSettings::kCustomClockFaceNameMax] = {};
    char clock_face_labels[kFilesystemClockFaceMax][64] = {};
    uint8_t clock_face_count = 0;
    lv_obj_t *flip_speed_label;
    lv_obj_t *flip_speed_options;
    lv_obj_t *colon_blink_label;
    lv_obj_t *colon_blink_options;
    lv_obj_t *continuous_seconds_label;
    lv_obj_t *continuous_seconds_options;
    lv_obj_t *screensaver_options;
    lv_obj_t *screensaver_items[
        static_cast<uint8_t>(ScreensaverMode::Count)];
    lv_obj_t *screensaver_delay_options;
    lv_obj_t *screensaver_delay_items[kScreensaverDelayCount];
    lv_obj_t *night_enabled_options;
    lv_obj_t *night_start_options;
    lv_obj_t *night_end_options;
    lv_obj_t *night_screen_options;
    lv_obj_t *night_off_options;
    lv_obj_t *chime_mode_options;
    SoundSelector chime_sound_selector;
    lv_obj_t *chime_volume_options;
    lv_obj_t *chime_quiet_options;
    lv_obj_t *chime_quiet_start_options;
    lv_obj_t *chime_quiet_end_options;
    lv_obj_t *wifi_enabled_options;
    lv_obj_t *wifi_status;
    lv_obj_t *rtc_status;
    lv_obj_t *update_status;
    lv_obj_t *update_progress;
    lv_obj_t *update_refresh_assets;
    lv_obj_t *update_refresh_assets_label;
    lv_obj_t *update_primary;
    lv_obj_t *update_primary_label;
    lv_obj_t *update_later;
    lv_obj_t *update_later_label;
    lv_obj_t *update_ignore;
    lv_obj_t *update_ignore_label;
    uint32_t update_last_refresh_ms = 0;
    lv_obj_t *about_logo;
    lv_obj_t *about_qr;
    lv_obj_t *about_author;
    lv_obj_t *about_link;
    lv_obj_t *previous;
    lv_obj_t *previous_label;
    lv_obj_t *exit;
    lv_obj_t *exit_label;
    lv_obj_t *next;
    lv_obj_t *next_label;
    lv_obj_t *brightness_label;
    lv_obj_t *screensaver_delay_label;
    lv_obj_t *dim_from_label;
    lv_obj_t *normal_at_label;
    lv_obj_t *screen_off_label;
    lv_obj_t *quiet_from_label;
    lv_obj_t *quiet_end_label;
    lv_obj_t *wifi_setup_label;
    lv_obj_t *maintenance_label;
    uint32_t wifi_refresh_ms = 0;
    lv_obj_t *clock_button_label;
    lv_obj_t *emulator_button_label;
    lv_obj_t *boot_mode_button_label;
    lv_obj_t *diagnostics_button_label;
    lv_obj_t *calibration_label;
};


static constexpr ScreensaverMode SCREENSAVER_OFF =
    ScreensaverMode::Off;
static constexpr ScreensaverMode SCREENSAVER_AFTER_DARK =
    ScreensaverMode::AfterDark;
static constexpr uint8_t SCREENSAVER_MODE_COUNT =
    static_cast<uint8_t>(ScreensaverMode::Count);

static constexpr size_t kScreensaverStarCount = 24;
static constexpr size_t kScreensaverMatrixColumnCount = 12;
static constexpr size_t kScreensaverPipeSegmentCount = 32;
static constexpr size_t kScreensaverFlyingClockCount = 5;

struct FlipCardAnimation
{
    lv_obj_t *card;
    lv_obj_t *left_pin;
    lv_obj_t *right_pin;
    lv_obj_t *top_panel;
    lv_obj_t *top_label;
    lv_obj_t *bottom_panel;
    lv_obj_t *bottom_label;
    lv_obj_t *top_flap;
    lv_obj_t *top_flap_label;
    lv_obj_t *bottom_flap;
    lv_obj_t *bottom_flap_label;
    char displayed[3];
    char pending[3];
    bool initialized;
    bool animating;
};

enum class CustomFaceWidgetType : uint8_t
{
    None,
    Flip,
    Odometer,
    Colon
};

struct CustomFaceWidget
{
    CustomFaceWidgetType type = CustomFaceWidgetType::None;
    lv_obj_t *root = nullptr;
    lv_obj_t *current[12] = {};
    lv_obj_t *next[12] = {};
    FlipCardAnimation flip_cards[12] = {};
    const lv_font_t *font = nullptr;
    lv_color_t stroke = lv_color_white();
    lv_text_align_t align = LV_TEXT_ALIGN_CENTER;
    char template_text[64] = {};
    char displayed[64] = {};
    int16_t width = 0;
    int16_t height = 0;
    int16_t text_y = 0;
    uint8_t character_count = 0;
    bool blink = false;
};

struct CustomFaceDynamicLine
{
    lv_obj_t *object = nullptr;
    lv_point_precise_t points[2] = {};
    face_render::Key hand = face_render::Key::Unknown;
    float fixed_angle = 0;
    int32_t rotation = INT32_MIN;
    float maximum = 0.0f;
    int16_t x = 0;
    int16_t y = 0;
    int16_t length = 0;
};

struct CustomFaceDynamicText
{
    lv_obj_t *parts[5] = {};
    const lv_font_t *font = nullptr;
    lv_color_t stroke = {};
    char template_text[192] = {};
    face_render::Condition visible_if = {};
    int16_t x = 0;
    int16_t y = 0;
    int16_t width = 0;
    lv_text_align_t align = LV_TEXT_ALIGN_LEFT;
    uint8_t part_count = 0;
    bool blink_colons = false;
    uint8_t active_parts = 0;
    face_render::Variant *variants = nullptr;
    size_t variant_count = 0;
};

struct CustomFaceDynamicImage
{
    lv_obj_t *object = nullptr;
    char template_text[128] = {};
    uint8_t path_index = 0;
};

struct CustomFaceVisibility
{
    lv_obj_t *object = nullptr;
    face_render::Condition expression = {};
};

struct ClockRenderSnapshot
{
    DateTime current;
    WeatherReading sensor;
    WifiModeSnapshot online;
    bool timer_active;
    char timer_remaining[12];
    bool alarm_indicator;
};

struct DiagnosticsSnapshot
{
    bool clock_pressed;
    bool alarm_pressed;
    bool floppy_inserted;
    bool touch_pressed;
    bool touchscreen_present;
    bool charging;
    int64_t encoder_position;
    char i2c_devices[48];
    char rtc_status[64];
    WifiModeSnapshot wifi;
};

class ClockView
{
public:
    void init(lv_obj_t *screen);
    void show(const ClockRenderSnapshot &snapshot);
    void update(const ClockRenderSnapshot &snapshot);
    void initScreensavers(lv_obj_t *screen);
    void showScreensaver(ScreensaverMode mode);
    void updateScreensaver(
        const ClockRenderSnapshot &snapshot);
    void activateScreensaverMode(
        ScreensaverMode mode, bool reset);
    void initExtendedScreensavers(lv_obj_t *parent);
    bool activateExtendedScreensaver(
        ScreensaverMode mode, bool reset);
    bool updateExtendedScreensaver(
        const ClockRenderSnapshot &snapshot);
    bool showCustomFace(const ClockRenderSnapshot &snapshot);
    void updateCustomFace(const ClockRenderSnapshot &snapshot);
    void refreshCustomFaceWidgets(const ClockRenderSnapshot &snapshot);
    void refreshCustomFaceLines(const ClockRenderSnapshot &snapshot);
    void hideCustomFace();

    lv_obj_t *custom_face;
    lv_obj_t *custom_error;
    char custom_loaded_name[AppSettings::kCustomClockFaceNameMax];
    char custom_image_paths[64][128];
    lv_point_precise_t custom_line_points[64][2];
    CustomFaceWidget custom_widgets[8];
    size_t custom_widget_count = 0;
    CustomFaceDynamicLine custom_lines[32];
    size_t custom_line_count = 0;
    bool custom_seconds_hand = false;
    uint32_t custom_line_ms = 0;
    CustomFaceDynamicText *custom_texts = nullptr;
    size_t custom_text_count = 0;
    CustomFaceDynamicImage *custom_images = nullptr;
    size_t custom_image_count = 0;
    CustomFaceVisibility *custom_visibility = nullptr;
    size_t custom_visibility_count = 0;
    uint32_t custom_random_interval_seconds = 0;
    uint32_t custom_random_bucket = 0;
    bool custom_loaded = false;
    bool render_paused = false;
    uint32_t custom_last_refresh_ms = 0;
    lv_obj_t *screensaver;
    lv_obj_t *screensaver_star_layer;
    lv_obj_t *screensaver_stars[kScreensaverStarCount];
    int16_t screensaver_star_x[kScreensaverStarCount];
    int16_t screensaver_star_y[kScreensaverStarCount];
    uint8_t screensaver_star_speed[kScreensaverStarCount];
    lv_obj_t *screensaver_clock;
    lv_obj_t *screensaver_time;
    int16_t screensaver_clock_x;
    int16_t screensaver_clock_y;
    int8_t screensaver_clock_dx;
    int8_t screensaver_clock_dy;
    lv_obj_t *screensaver_logo_layer;
    lv_obj_t *screensaver_logo;
    int16_t screensaver_logo_x;
    int16_t screensaver_logo_y;
    int8_t screensaver_logo_dx;
    int8_t screensaver_logo_dy;
    lv_obj_t *screensaver_matrix_layer;
    lv_obj_t *screensaver_matrix_columns[
        kScreensaverMatrixColumnCount];
    char screensaver_matrix_text[
        kScreensaverMatrixColumnCount][24];
    int16_t screensaver_matrix_y[
        kScreensaverMatrixColumnCount];
    uint8_t screensaver_matrix_speed[
        kScreensaverMatrixColumnCount];
    lv_obj_t *screensaver_pipe_layer;
    lv_obj_t *screensaver_pipe_segments[
        kScreensaverPipeSegmentCount];
    uint8_t screensaver_pipe_index;
    int16_t screensaver_pipe_x;
    int16_t screensaver_pipe_y;
    int8_t screensaver_pipe_direction;
    uint8_t screensaver_pipe_color;
    lv_obj_t *screensaver_flying_layer;
    lv_obj_t *screensaver_flying_clocks[
        kScreensaverFlyingClockCount];
    lv_obj_t *screensaver_flying_times[
        kScreensaverFlyingClockCount];
    int16_t screensaver_flying_x[
        kScreensaverFlyingClockCount];
    int16_t screensaver_flying_y[
        kScreensaverFlyingClockCount];
    int8_t screensaver_flying_dx[
        kScreensaverFlyingClockCount];
    int8_t screensaver_flying_dy[
        kScreensaverFlyingClockCount];
    ScreensaverMode screensaver_active_mode =
        ScreensaverMode::Off;
    unsigned long screensaver_random_due_ms = 0;
    int last_second = -1;
    int16_t gauge_width = 0;
    int16_t gauge_box_width = 0;
    unsigned long screensaver_last_move_ms = 0;
    int screensaver_last_second = -1;
    bool screensaver_active = false;
    unsigned long last_activity_ms = 0;
    unsigned long last_update_ms = 0;
    ClockRenderSnapshot screensaver_snapshot{};
    unsigned long screensaver_snapshot_ms = 0;
    lv_obj_t *screensaver_canvas = nullptr;
    lv_obj_t *screensaver_photo = nullptr;
    uint8_t *screensaver_canvas_buffer = nullptr;
    lv_draw_buf_t *screensaver_toaster_atlas = nullptr;
    lv_draw_buf_t *screensaver_fish_atlas = nullptr;
    lv_draw_buf_t *screensaver_error_atlas = nullptr;
    alignas(2) uint8_t screensaver_state[2200] = {};
    int16_t screensaver_x[64] = {};
    int16_t screensaver_y[64] = {};
    int8_t screensaver_dx[64] = {};
    int8_t screensaver_dy[64] = {};
    uint32_t screensaver_extended_frame = 0;
    uint32_t screensaver_photo_due_ms = 0;
    uint8_t screensaver_photo_transition = 0;
    bool screensaver_photo_loaded = false;
    char screensaver_photo_path[96] = "";
};

class DiagnosticsView
{
public:
    void init(lv_obj_t *screen);
    void update(const DiagnosticsSnapshot &snapshot);

    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *status;
    lv_obj_t *back_label;
    unsigned long last_update_ms = 0;
};

class WifiSetupView
{
public:
    void init(lv_obj_t *screen);

    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *qr;
    lv_obj_t *status;
    lv_obj_t *back_label;
    unsigned long last_update_ms = 0;
};

class MqttNotificationView
{
public:
    void init(lv_obj_t *screen);
    void show(const MqttMessage &message);
    void hide();

    lv_obj_t *panel = nullptr;
    lv_obj_t *title = nullptr;
    lv_obj_t *message = nullptr;
    lv_obj_t *ok_button = nullptr;
};

static constexpr BootBrightness BOOT_BRIGHTNESS_LATEST =
    BootBrightness::Latest;
static constexpr BootBrightness BOOT_BRIGHTNESS_LOWEST =
    BootBrightness::Lowest;
static constexpr BootBrightness BOOT_BRIGHTNESS_HIGHEST =
    BootBrightness::Highest;

static constexpr NightDisplayState NIGHT_DISPLAY_NORMAL =
    NightDisplayState::Normal;
static constexpr NightDisplayState NIGHT_DISPLAY_DIMMED =
    NightDisplayState::Dimmed;
static constexpr NightDisplayState NIGHT_DISPLAY_OFF =
    NightDisplayState::Off;

static constexpr ChimeMode CHIME_MODE_OFF = ChimeMode::Off;
static constexpr ChimeMode CHIME_MODE_HOURLY =
    ChimeMode::Hourly;
static constexpr ChimeMode CHIME_MODE_QUARTER_HOUR =
    ChimeMode::QuarterHour;
static constexpr uint8_t CHIME_MODE_COUNT =
    static_cast<uint8_t>(ChimeMode::Count);

static constexpr UiState UI_STATE_EMPTY_SCREEN =
    UiState::EmptyScreen;
static constexpr UiState UI_STATE_WAIT_STARTUP_SOUND =
    UiState::WaitStartupSound;
static constexpr UiState UI_STATE_WAIT_FLOPPY_1 =
    UiState::WaitFloppy1;
static constexpr UiState UI_STATE_WAIT_FLOPPY_2 =
    UiState::WaitFloppy2;
static constexpr UiState UI_STATE_FLOPPY_INSERTED =
    UiState::FloppyInserted;
static constexpr UiState UI_STATE_BOOT_PLUGINS =
    UiState::BootPlugins;
static constexpr UiState UI_STATE_WAIT_FLOPPY_SOUND =
    UiState::WaitFloppySound;
static constexpr UiState UI_STATE_NORMAL = UiState::Normal;
static constexpr UiState UI_STATE_SET_DATETIME =
    UiState::SetDateTime;
static constexpr UiState UI_STATE_CALIBRATION =
    UiState::Calibration;
static constexpr UiState UI_STATE_BOOT_OPTIONS =
    UiState::BootOptions;
static constexpr UiState UI_STATE_EMULATOR = UiState::Emulator;
static constexpr UiState UI_STATE_DIAGNOSTICS =
    UiState::Diagnostics;
static constexpr UiState UI_STATE_ALARM_EDITOR =
    UiState::AlarmEditor;
static constexpr UiState UI_STATE_ALARM_RINGING =
    UiState::AlarmRinging;
static constexpr UiState UI_STATE_TIMER_EDITOR =
    UiState::TimerEditor;
static constexpr UiState UI_STATE_TIMER_FINISHED =
    UiState::TimerFinished;
static constexpr UiState UI_STATE_WIFI_SETUP =
    UiState::WifiSetup;
