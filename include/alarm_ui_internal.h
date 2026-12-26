#pragma once

#include "alarm_ui.h"
#include "sound_selector.h"

#include <string.h>

enum AlarmEditorPage
{
    ALARM_PAGE_HOME,
    ALARM_PAGE_SELECT,
    ALARM_PAGE_TIME,
    ALARM_PAGE_DAYS,
    ALARM_PAGE_OPTIONS,
    ALARM_PAGE_LABEL,
    ALARM_PAGE_SOUND,
    ALARM_PAGE_VOLUME,
    ALARM_PAGE_ACTIONS,
    ALARM_PAGE_COUNT
};

struct AlarmEditorUi
{
    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *pages[ALARM_PAGE_COUNT];
    lv_obj_t *slot_matrix;
    lv_obj_t *enabled_matrix;
    lv_obj_t *time_value;
    lv_obj_t *time_matrix;
    lv_obj_t *days_matrix;
    lv_obj_t *options_matrix;
    lv_obj_t *label_value;
    lv_obj_t *label_matrix;
    SoundSelector sound_selector;
    lv_obj_t *volume_matrix;
    lv_obj_t *summary;
    lv_obj_t *previous;
    lv_obj_t *previous_label;
    lv_obj_t *exit;
    lv_obj_t *exit_label;
    lv_obj_t *next;
    lv_obj_t *next_label;
    lv_obj_t *home_alarm_label;
    lv_obj_t *home_timer_label;
    lv_obj_t *upcoming;
    lv_obj_t *save_label;
};

struct AlarmRingingUi
{
    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *time;
    lv_obj_t *sound;
    lv_obj_t *snooze_label;
    lv_obj_t *dismiss_label;
};

struct AlarmService::State
{
    Preferences *preferences = nullptr;
    AlarmSettings alarms[kAlarmCount] = {};
    AlarmSettings edit_alarms[kAlarmCount] = {};
    char alarm_sound_paths[kAlarmCount][SOUND_SELECTOR_PATH_MAX] = {};
    char edit_alarm_sound_paths[kAlarmCount][SOUND_SELECTOR_PATH_MAX] = {};
    uint32_t last_trigger_minute[kAlarmCount] = {};
    bool snoozed[kAlarmCount] = {};
    uint32_t snooze_deadline_ms[kAlarmCount] = {};
    uint32_t pending_at[kAlarmCount] = {};
    uint32_t observed_minute = 0;
    bool overdue = false;
    size_t selected_alarm = 0;
    AlarmEditorPage editor_page = ALARM_PAGE_HOME;
    AlarmEditorUi editor = {};
    AlarmRingingUi ringing = {};
    AppEventSink *events = nullptr;
    char slot_labels[kAlarmCount][24] = {};
    const char *slot_map[kAlarmCount + 2] = {}; // two rows and terminator
    const char *enabled_map[3] = {};
    const char *time_map[5] = {};
    const char *days_map[9] = {};
    const char *options_map[6] = {};
    const char *label_map[7] = {};
    const char *page_names[ALARM_PAGE_COUNT] = {};
};

void alarm_storage_begin(AlarmService &service, Preferences &preferences);
bool alarm_storage_save(AlarmService &owner);
bool alarm_config_is_valid(const AlarmSettings &alarm);
void alarm_ringing_begin(AlarmService &owner, lv_obj_t *screen);
void alarm_ringing_hide(AlarmService &owner);
void alarm_ringing_show(AlarmService &owner, size_t alarm_index);
void alarm_ringing_update(AlarmService &owner, size_t alarm_index, uint32_t elapsed_ms);
void alarm_ringing_refresh_language(AlarmService &owner);
