#include "ui/navigation.h"
#include "alarm_ui_internal.h"
#include "audio_volume.h"
#include "localization.h"
#include "sound_selector.h"

#include <stdio.h>
#include <string.h>

using AlarmConfig = AlarmSettings;
LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_48);
static const char *g_volume_map[] = {
    "10%", "20%", "40%", "\n",
    "60%", "80%", "100%", ""};

static void UpdateAlarmSlots(AlarmService::State &model)
{
    size_t entry = 0;
    for (size_t i = 0; i < kAlarmCount; ++i)
    {
        if (i == kAlarmCount / 2)
            model.slot_map[entry++] = "\n";
        const auto &alarm = model.edit_alarms[i];
        snprintf(model.slot_labels[i], sizeof(model.slot_labels[i]),
                 "%s %u\n%02u:%02u", tr("Alarm"), unsigned(i + 1),
                 unsigned(alarm.hour), unsigned(alarm.minute));
        model.slot_map[entry++] = model.slot_labels[i];
    }
    model.slot_map[entry] = "";
}

static void UpdateLanguageMaps(AlarmService &owner)
{
    auto &model = owner.state();
    UpdateAlarmSlots(model);
    model.enabled_map[0] = tr("Disabled"); model.enabled_map[1] = tr("Enabled"); model.enabled_map[2] = "";
    model.time_map[0] = tr("Hour -"); model.time_map[1] = tr("Hour +"); model.time_map[2] = tr("Minute -"); model.time_map[3] = tr("Minute +"); model.time_map[4] = "";
    model.days_map[0] = tr("Mon"); model.days_map[1] = tr("Tue"); model.days_map[2] = tr("Wed"); model.days_map[3] = tr("Thu"); model.days_map[4] = "\n"; model.days_map[5] = tr("Fri"); model.days_map[6] = tr("Sat"); model.days_map[7] = tr("Sun"); model.days_map[8] = "";
    model.page_names[0] = tr("Alarm / Timer"); model.page_names[1] = tr("Alarm"); model.page_names[2] = tr("Time"); model.page_names[3] = tr("Days"); model.page_names[4] = tr("Options"); model.page_names[5] = tr("Label"); model.page_names[6] = tr("Sound"); model.page_names[7] = tr("Volume"); model.page_names[8] = tr("Actions");
    model.options_map[0] = tr("One time"); model.options_map[1] = tr("Gradual volume"); model.options_map[2] = "\n"; model.options_map[3] = tr("Sunrise screen"); model.options_map[4] = tr("Repeat"); model.options_map[5] = "";
    model.label_map[0] = tr("Alarm"); model.label_map[1] = tr("Wake up"); model.label_map[2] = "\n"; model.label_map[3] = tr("Work"); model.label_map[4] = tr("Medicine"); model.label_map[5] = tr("None"); model.label_map[6] = "";
}

static void SetMatrixChecked(lv_obj_t *matrix,
                             size_t button_count,
                             size_t checked)
{
    lv_buttonmatrix_clear_button_ctrl_all(
        matrix, LV_BUTTONMATRIX_CTRL_CHECKED);
    if (checked < button_count)
    {
        lv_buttonmatrix_set_button_ctrl(
            matrix,
            (uint32_t)checked,
            LV_BUTTONMATRIX_CTRL_CHECKED);
        lv_buttonmatrix_set_selected_button(matrix, (uint32_t)checked);
    }
}

static void StyleMatrix(lv_obj_t *matrix)
{
    const lv_style_selector_t checked_items =
        (lv_style_selector_t)LV_PART_ITEMS |
        (lv_style_selector_t)LV_STATE_CHECKED;
    const lv_style_selector_t pressed_items =
        (lv_style_selector_t)LV_PART_ITEMS |
        (lv_style_selector_t)LV_STATE_PRESSED;

    lv_obj_set_style_bg_opa(matrix, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(matrix, 0, 0);
    lv_obj_set_style_radius(matrix, 0, 0);
    lv_obj_set_style_pad_all(matrix, 0, 0);
    lv_obj_set_style_pad_row(matrix, 6, 0);
    lv_obj_set_style_pad_column(matrix, 6, 0);
    lv_obj_set_style_text_font(matrix, &lv_font_chicago_8, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(matrix, lv_color_white(), LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(matrix, LV_OPA_COVER, LV_PART_ITEMS);
    lv_obj_set_style_text_color(matrix, lv_color_black(), LV_PART_ITEMS);
    lv_obj_set_style_border_color(matrix, lv_color_black(), LV_PART_ITEMS);
    lv_obj_set_style_border_width(matrix, 1, LV_PART_ITEMS);
    lv_obj_set_style_radius(matrix, 4, LV_PART_ITEMS);
    lv_obj_set_style_shadow_width(matrix, 0, LV_PART_ITEMS);
    lv_obj_set_style_outline_width(matrix, 0, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(matrix, lv_color_black(), checked_items);
    lv_obj_set_style_text_color(matrix, lv_color_white(), checked_items);
    lv_obj_set_style_bg_color(matrix, lv_color_black(), pressed_items);
    lv_obj_set_style_text_color(matrix, lv_color_white(), pressed_items);
}

static void ButtonVisualEvent(lv_event_t *event)
{
    lv_obj_t *label = (lv_obj_t *)lv_event_get_user_data(event);
    if (!label)
        return;

    lv_obj_set_style_text_color(
        label,
        lv_event_get_code(event) == LV_EVENT_PRESSED
            ? lv_color_white()
            : lv_color_black(),
        0);
}

static lv_obj_t *CreateButton(AlarmService &owner, lv_obj_t *parent,
                              const char *text,
                              lv_event_cb_t callback)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_set_style_bg_color(button, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, lv_color_black(), 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_radius(button, 4, 0);
    lv_obj_set_style_shadow_width(button, 0, 0);
    lv_obj_set_style_outline_width(button, 0, 0);
    lv_obj_set_style_bg_color(button, lv_color_black(), LV_STATE_PRESSED);

    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_obj_center(label);

    lv_obj_add_event_cb(
        button, ButtonVisualEvent, LV_EVENT_PRESSED, label);
    lv_obj_add_event_cb(
        button, ButtonVisualEvent, LV_EVENT_RELEASED, label);
    lv_obj_add_event_cb(
        button, ButtonVisualEvent, LV_EVENT_PRESS_LOST, label);
    lv_obj_add_event_cb(button, callback, LV_EVENT_CLICKED, &owner);
    return button;
}

static void UpdateTimeValue(AlarmService &owner)
{
    auto &model = owner.state();
    if (!model.editor.time_value || model.selected_alarm >= kAlarmCount)
        return;

    const AlarmConfig &alarm = model.edit_alarms[model.selected_alarm];
    char text[8];
    snprintf(text, sizeof(text), "%02u:%02u",
             (unsigned)alarm.hour, (unsigned)alarm.minute);
    lv_label_set_text(model.editor.time_value, text);
}

static void UpdateSummary(AlarmService &owner)
{
    auto &model = owner.state();
    if (!model.editor.summary || model.selected_alarm >= kAlarmCount)
        return;

    const AlarmConfig &alarm = model.edit_alarms[model.selected_alarm];
    static const char *day_names[] = {
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    char days[48] = {};
    size_t day_count = 0;
    for (size_t i = 0; i < 7; ++i)
    {
        if ((alarm.weekdays & (uint8_t)(1U << i)) != 0)
        {
            if (day_count++)
                strlcat(days, " ", sizeof(days));
            strlcat(days, tr(day_names[i]), sizeof(days));
        }
    }
    if (day_count == 0)
        strlcpy(days, "-", sizeof(days));

    const char *label = alarm.label[0]
                            ? alarm.label
                            : tr("Alarm");
    char features[64] = {};
    if (alarm.gradual_volume)
        strlcpy(features, tr("Gradual"), sizeof(features));
    if (alarm.sunrise)
    {
        if (features[0])
            strlcat(features, " + ", sizeof(features));
        strlcat(features, tr("Sunrise"), sizeof(features));
    }

    char text[220];
    snprintf(text, sizeof(text),
             "%s %u - %s: %02u:%02u  %s\n%s: %s\n%s  %u%%  %s",
             tr("Alarm"),
             (unsigned)model.selected_alarm + 1,
             label,
             (unsigned)alarm.hour,
             (unsigned)alarm.minute,
             alarm.enabled ? tr("Enabled") : tr("Disabled"),
             alarm.one_time ? tr("Schedule") : tr("Days"),
             alarm.one_time ? tr("One time") : days,
             SoundSelector::displayName(
                 model.edit_alarm_sound_paths[model.selected_alarm]),
             (unsigned)audio_volume_from_index(alarm.volume),
             features);
    lv_label_set_text(model.editor.summary, text);
}

static void UpdateUpcoming(AlarmService &owner, const DateTime &now)
{
    auto &model = owner.state();
    if (!model.editor.upcoming)
        return;

    UpcomingAlarm upcoming;
    if (!owner.upcoming(now, upcoming))
    {
        lv_label_set_text(
            model.editor.upcoming, tr("No upcoming alarm"));
        return;
    }

    static const char *day_names[] = {
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    const char *day =
        upcoming.day_offset == 0
            ? tr("Today")
            : (upcoming.day_offset == 1
                   ? tr("Tomorrow")
                   : tr(day_names[upcoming.weekday]));
    const char *label = upcoming.label[0]
                            ? upcoming.label
                            : tr("Alarm");
    char text[80];
    snprintf(
        text, sizeof(text), "%s: %s - %s %02u:%02u",
        tr("Next alarm"), label, day,
        (unsigned)upcoming.hour,
        (unsigned)upcoming.minute);
    lv_label_set_text(model.editor.upcoming, text);
}

static void TimeEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;

    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(model.editor.time_matrix);
    AlarmConfig &alarm = model.edit_alarms[model.selected_alarm];
    switch (selected)
    {
    case 0:
        alarm.hour = (uint8_t)((alarm.hour + 23) % 24);
        break;
    case 1:
        alarm.hour = (uint8_t)((alarm.hour + 1) % 24);
        break;
    case 2:
        alarm.minute = (uint8_t)((alarm.minute + 59) % 60);
        break;
    case 3:
        alarm.minute = (uint8_t)((alarm.minute + 1) % 60);
        break;
    default:
        return;
    }
    UpdateTimeValue(owner);
}

static void EnabledEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;

    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(model.editor.enabled_matrix);
    if (selected < 2)
        model.edit_alarms[model.selected_alarm].enabled = selected == 1;
}

static void DaysEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;

    AlarmConfig &alarm = model.edit_alarms[model.selected_alarm];
    alarm.weekdays = 0;
    for (size_t i = 0; i < 7; ++i)
    {
        if (lv_buttonmatrix_has_button_ctrl(
                model.editor.days_matrix,
                (uint32_t)i,
                LV_BUTTONMATRIX_CTRL_CHECKED))
        {
            alarm.weekdays |= (uint8_t)(1U << i);
        }
    }
}

static void UpdateOptionsMatrix(AlarmService &owner)
{
    auto &model = owner.state();
    if (!model.editor.options_matrix ||
        model.selected_alarm >= kAlarmCount)
    {
        return;
    }

    const AlarmConfig &alarm =
        model.edit_alarms[model.selected_alarm];
    lv_buttonmatrix_clear_button_ctrl_all(
        model.editor.options_matrix,
        LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_button_ctrl(
        model.editor.options_matrix,
        alarm.one_time ? 0 : 3,
        LV_BUTTONMATRIX_CTRL_CHECKED);
    if (alarm.gradual_volume)
    {
        lv_buttonmatrix_set_button_ctrl(
            model.editor.options_matrix, 1,
            LV_BUTTONMATRIX_CTRL_CHECKED);
    }
    if (alarm.sunrise)
    {
        lv_buttonmatrix_set_button_ctrl(
            model.editor.options_matrix, 2,
            LV_BUTTONMATRIX_CTRL_CHECKED);
    }
}

static void OptionsEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;

    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(
            model.editor.options_matrix);
    AlarmConfig &alarm =
        model.edit_alarms[model.selected_alarm];
    switch (selected)
    {
    case 0:
        alarm.one_time = 1;
        break;
    case 1:
        alarm.gradual_volume = !alarm.gradual_volume;
        break;
    case 2:
        alarm.sunrise = !alarm.sunrise;
        break;
    case 3:
        alarm.one_time = 0;
        break;
    default:
        return;
    }
    UpdateOptionsMatrix(owner);
}

static const char *AlarmPresetLabel(uint32_t selected)
{
    switch (selected)
    {
    case 0:
        return tr("Alarm");
    case 1:
        return tr("Wake up");
    case 2:
        return tr("Work");
    case 3:
        return tr("Medicine");
    case 4:
        return "";
    default:
        return nullptr;
    }
}

static void UpdateLabelValue(AlarmService &owner)
{
    auto &model = owner.state();
    if (!model.editor.label_value ||
        model.selected_alarm >= kAlarmCount)
    {
        return;
    }
    const char *label =
        model.edit_alarms[model.selected_alarm].label;
    lv_label_set_text(
        model.editor.label_value,
        label[0] ? label : tr("No label"));
}

static void LabelEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(
            model.editor.label_matrix);
    const char *label = AlarmPresetLabel(selected);
    if (!label)
        return;
    strlcpy(
        model.edit_alarms[model.selected_alarm].label,
        label,
        sizeof(model.edit_alarms[model.selected_alarm].label));
    UpdateLabelValue(owner);
}

static void SoundChanged(const char *path, void *user_data)
{
    auto &owner = *static_cast<AlarmService *>(user_data);
    auto &model = owner.state();
    if (!path || model.selected_alarm >= kAlarmCount)
        return;
    strlcpy(
        model.edit_alarm_sound_paths[model.selected_alarm], path,
        SOUND_SELECTOR_PATH_MAX);
}

static void VolumeEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.selected_alarm >= kAlarmCount)
        return;

    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(model.editor.volume_matrix);
    if (selected < kAudioVolumeLevelCount)
    {
        model.edit_alarms[model.selected_alarm].volume = (uint8_t)selected;
        model.editor.sound_selector.setPreviewVolume(
            audio_volume_from_index(selected));
    }
}

static void LoadEditorAlarm(AlarmService &owner, size_t alarm_index)
{
    auto &model = owner.state();
    if (alarm_index >= kAlarmCount)
        return;

    const AlarmConfig &alarm = model.edit_alarms[alarm_index];
    SetMatrixChecked(model.editor.enabled_matrix, 2, alarm.enabled ? 1 : 0);

    lv_buttonmatrix_clear_button_ctrl_all(
        model.editor.days_matrix, LV_BUTTONMATRIX_CTRL_CHECKED);
    for (size_t i = 0; i < 7; ++i)
    {
        if ((alarm.weekdays & (uint8_t)(1U << i)) != 0)
        {
            lv_buttonmatrix_set_button_ctrl(
                model.editor.days_matrix,
                (uint32_t)i,
                LV_BUTTONMATRIX_CTRL_CHECKED);
        }
    }
    model.editor.sound_selector.setPath(
        model.edit_alarm_sound_paths[alarm_index]);
    const char *resolved_sound =
        model.editor.sound_selector.path();
    if (resolved_sound)
    {
        strlcpy(
            model.edit_alarm_sound_paths[alarm_index],
            resolved_sound, SOUND_SELECTOR_PATH_MAX);
    }
    model.editor.sound_selector.setPreviewVolume(
        audio_volume_from_index(alarm.volume));
    SetMatrixChecked(
        model.editor.volume_matrix, kAudioVolumeLevelCount, alarm.volume);
    UpdateOptionsMatrix(owner);
    UpdateLabelValue(owner);
    UpdateTimeValue(owner);
    UpdateSummary(owner);
}

static void SlotEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(model.editor.slot_matrix);
    if (selected >= kAlarmCount || selected == model.selected_alarm)
        return;

    model.selected_alarm = (size_t)selected;
    LoadEditorAlarm(owner, model.selected_alarm);
}

static void finish_editor(AlarmService &owner, navigation::Exit action)
{
    auto &model = owner.state();
    const auto exit = navigation::leaveEditor(UiState::AlarmEditor, action);
    if (exit.commit)
    {
        for (size_t i = 0; i < kAlarmCount; ++i)
            owner.updateSchedule(i, model.edit_alarms[i]);
        memcpy(
            model.alarm_sound_paths, model.edit_alarm_sound_paths,
            sizeof(model.alarm_sound_paths));
        alarm_storage_save(owner);
    }
    if (model.events)
        model.events->requestState(exit.next);
}

static void SaveEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Save);
}

static void CancelEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Cancel);
}

static void SetEditorPage(AlarmService &owner, AlarmEditorPage page);

static void OpenTimerEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.events)
        model.events->requestState(UiState::TimerEditor);
}

static void OpenAlarmSettingsEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    SetEditorPage(owner, ALARM_PAGE_SELECT);
}

static void SetEditorPage(AlarmService &owner, AlarmEditorPage page)
{
    auto &model = owner.state();
    if (page >= ALARM_PAGE_COUNT)
        return;

    model.editor_page = page;
    if (page == ALARM_PAGE_SELECT)
        UpdateAlarmSlots(model);
    for (size_t i = 0; i < ALARM_PAGE_COUNT; ++i)
        lv_obj_add_flag(model.editor.pages[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(model.editor.pages[page], LV_OBJ_FLAG_HIDDEN);

    char title[40];
    snprintf(title, sizeof(title), "%s - %s (%u/%u)",
             tr("Alarms"), model.page_names[page],
             (unsigned)page + 1,
             (unsigned)ALARM_PAGE_COUNT);
    lv_label_set_text(model.editor.title, title);

    if (page == ALARM_PAGE_HOME)
        lv_obj_add_flag(model.editor.previous, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(model.editor.previous, LV_OBJ_FLAG_HIDDEN);

    if (page == ALARM_PAGE_ACTIONS)
        lv_obj_add_flag(model.editor.next, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(model.editor.next, LV_OBJ_FLAG_HIDDEN);

    if (page == ALARM_PAGE_ACTIONS)
        UpdateSummary(owner);
}

static void PreviousPageEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.editor_page > ALARM_PAGE_HOME)
        SetEditorPage(owner, (AlarmEditorPage)(model.editor_page - 1));
}

static void NextPageEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.editor_page < ALARM_PAGE_ACTIONS)
        SetEditorPage(owner, (AlarmEditorPage)(model.editor_page + 1));
}

static void SnoozeEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.events)
        model.events->snoozeActiveAlarm();
}

static void DismissEvent(lv_event_t *event)
{
    auto &owner = *static_cast<AlarmService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.events)
        model.events->dismissActiveAlarm();
}

static lv_obj_t *CreateEditorPage(lv_obj_t *parent)
{
    lv_obj_t *page = lv_obj_create(parent);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(page);
    lv_obj_set_size(page, 276, 130);
    lv_obj_align(page, LV_ALIGN_TOP_MID, 0, 18);
    lv_obj_add_flag(page, LV_OBJ_FLAG_HIDDEN);
    return page;
}

static void SetClickOnRelease(lv_obj_t *matrix)
{
    lv_buttonmatrix_set_button_ctrl_all(
        matrix, LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
}

static void InitEditorUi(AlarmService &owner, lv_obj_t *screen)
{
    auto &model = owner.state();
    UpdateLanguageMaps(owner);
    model.editor.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        model.editor.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(model.editor.panel, 292, 208);
    lv_obj_center(model.editor.panel);
    lv_obj_set_style_bg_color(model.editor.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(model.editor.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(model.editor.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(model.editor.panel, 2, 0);
    lv_obj_set_style_radius(model.editor.panel, 0, 0);
    lv_obj_set_style_pad_all(model.editor.panel, 6, 0);

    model.editor.title = lv_label_create(model.editor.panel);
    lv_label_set_text(model.editor.title, tr("Alarms"));
    lv_obj_set_style_text_font(model.editor.title, &lv_font_chicago_8, 0);
    lv_obj_align(model.editor.title, LV_ALIGN_TOP_MID, 0, 0);

    for (size_t i = 0; i < ALARM_PAGE_COUNT; ++i)
        model.editor.pages[i] = CreateEditorPage(model.editor.panel);

    lv_obj_t *home_page = model.editor.pages[ALARM_PAGE_HOME];
    model.editor.upcoming = lv_label_create(home_page);
    lv_label_set_text(
        model.editor.upcoming, tr("No upcoming alarm"));
    lv_obj_set_width(model.editor.upcoming, 260);
    lv_label_set_long_mode(
        model.editor.upcoming, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_font(
        model.editor.upcoming, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        model.editor.upcoming, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        model.editor.upcoming, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *alarm_button =
        CreateButton(owner, home_page, tr("Alarm"),
                     OpenAlarmSettingsEvent);
    model.editor.home_alarm_label = lv_obj_get_child(alarm_button, 0);
    lv_obj_set_size(alarm_button, 124, 102);
    lv_obj_align(alarm_button, LV_ALIGN_BOTTOM_LEFT, 8, 0);

    lv_obj_t *timer_button =
        CreateButton(owner, home_page, tr("Timer"),
                     OpenTimerEvent);
    model.editor.home_timer_label = lv_obj_get_child(timer_button, 0);
    lv_obj_set_size(timer_button, 124, 102);
    lv_obj_align(timer_button, LV_ALIGN_BOTTOM_RIGHT, -8, 0);

    lv_obj_t *select_page = model.editor.pages[ALARM_PAGE_SELECT];
    model.editor.slot_matrix = lv_buttonmatrix_create(select_page);
    lv_buttonmatrix_set_map(model.editor.slot_matrix, model.slot_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.editor.slot_matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(model.editor.slot_matrix, true);
    SetClickOnRelease(model.editor.slot_matrix);
    lv_obj_set_size(model.editor.slot_matrix, 268, 80);
    lv_obj_align(model.editor.slot_matrix, LV_ALIGN_TOP_MID, 0, 0);
    StyleMatrix(model.editor.slot_matrix);
    lv_obj_add_event_cb(
        model.editor.slot_matrix, SlotEvent, LV_EVENT_VALUE_CHANGED, &owner);

    model.editor.enabled_matrix = lv_buttonmatrix_create(select_page);
    lv_buttonmatrix_set_map(model.editor.enabled_matrix, model.enabled_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.editor.enabled_matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(model.editor.enabled_matrix, true);
    SetClickOnRelease(model.editor.enabled_matrix);
    lv_obj_set_size(model.editor.enabled_matrix, 268, 42);
    lv_obj_align(model.editor.enabled_matrix, LV_ALIGN_BOTTOM_MID, 0, 0);
    StyleMatrix(model.editor.enabled_matrix);
    lv_obj_add_event_cb(
        model.editor.enabled_matrix, EnabledEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *time_page = model.editor.pages[ALARM_PAGE_TIME];
    model.editor.time_value = lv_label_create(time_page);
    lv_label_set_text(model.editor.time_value, "00:00");
    lv_obj_set_style_text_font(
        model.editor.time_value, &lv_font_chicago_48, 0);
    lv_obj_align(model.editor.time_value, LV_ALIGN_TOP_MID, 0, -5);

    model.editor.time_matrix = lv_buttonmatrix_create(time_page);
    lv_buttonmatrix_set_map(model.editor.time_matrix, model.time_map);
    SetClickOnRelease(model.editor.time_matrix);
    lv_obj_set_size(model.editor.time_matrix, 260, 60);
    lv_obj_align(model.editor.time_matrix, LV_ALIGN_BOTTOM_MID, 0, 0);
    StyleMatrix(model.editor.time_matrix);
    lv_obj_add_event_cb(
        model.editor.time_matrix, TimeEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *days_page = model.editor.pages[ALARM_PAGE_DAYS];
    model.editor.days_matrix = lv_buttonmatrix_create(days_page);
    lv_buttonmatrix_set_map(model.editor.days_matrix, model.days_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.editor.days_matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(model.editor.days_matrix, false);
    SetClickOnRelease(model.editor.days_matrix);
    lv_obj_set_size(model.editor.days_matrix, 260, 124);
    lv_obj_center(model.editor.days_matrix);
    StyleMatrix(model.editor.days_matrix);
    lv_obj_add_event_cb(
        model.editor.days_matrix, DaysEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *options_page =
        model.editor.pages[ALARM_PAGE_OPTIONS];
    model.editor.options_matrix =
        lv_buttonmatrix_create(options_page);
    lv_buttonmatrix_set_map(
        model.editor.options_matrix, model.options_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.editor.options_matrix,
        LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(
        model.editor.options_matrix, false);
    SetClickOnRelease(model.editor.options_matrix);
    lv_obj_set_size(model.editor.options_matrix, 260, 124);
    lv_obj_center(model.editor.options_matrix);
    StyleMatrix(model.editor.options_matrix);
    lv_obj_add_event_cb(
        model.editor.options_matrix, OptionsEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *label_page =
        model.editor.pages[ALARM_PAGE_LABEL];
    model.editor.label_value = lv_label_create(label_page);
    lv_label_set_text(
        model.editor.label_value, tr("No label"));
    lv_obj_set_width(model.editor.label_value, 260);
    lv_obj_set_style_text_font(
        model.editor.label_value, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        model.editor.label_value, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(
        model.editor.label_value, LV_ALIGN_TOP_MID, 0, 2);

    model.editor.label_matrix =
        lv_buttonmatrix_create(label_page);
    lv_buttonmatrix_set_map(
        model.editor.label_matrix, model.label_map);
    SetClickOnRelease(model.editor.label_matrix);
    lv_obj_set_size(model.editor.label_matrix, 260, 96);
    lv_obj_align(
        model.editor.label_matrix, LV_ALIGN_BOTTOM_MID, 0, 0);
    StyleMatrix(model.editor.label_matrix);
    lv_obj_add_event_cb(
        model.editor.label_matrix, LabelEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *sound_page = model.editor.pages[ALARM_PAGE_SOUND];
    model.editor.sound_selector.begin(
        sound_page,
        "/quack.mp3",
        audio_volume_from_index(kDefaultAudioVolumeIndex),
        *model.events, SoundChanged,
        &owner);

    lv_obj_t *volume_page = model.editor.pages[ALARM_PAGE_VOLUME];
    model.editor.volume_matrix = lv_buttonmatrix_create(volume_page);
    lv_buttonmatrix_set_map(model.editor.volume_matrix, g_volume_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.editor.volume_matrix, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(model.editor.volume_matrix, true);
    SetClickOnRelease(model.editor.volume_matrix);
    lv_obj_set_size(model.editor.volume_matrix, 260, 124);
    lv_obj_center(model.editor.volume_matrix);
    StyleMatrix(model.editor.volume_matrix);
    lv_obj_add_event_cb(
        model.editor.volume_matrix, VolumeEvent,
        LV_EVENT_VALUE_CHANGED, &owner);

    lv_obj_t *actions_page = model.editor.pages[ALARM_PAGE_ACTIONS];
    model.editor.summary = lv_label_create(actions_page);
    lv_label_set_text(model.editor.summary, "");
    lv_obj_set_width(model.editor.summary, 260);
    lv_obj_set_style_text_font(
        model.editor.summary, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_align(
        model.editor.summary, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(model.editor.summary, 3, 0);
    lv_obj_align(model.editor.summary, LV_ALIGN_TOP_MID, 0, 4);

    lv_obj_t *save =
        CreateButton(owner, actions_page, tr("Save"), SaveEvent);
    model.editor.save_label = lv_obj_get_child(save, 0);
    lv_obj_set_size(save, 260, 58);
    lv_obj_align(save, LV_ALIGN_BOTTOM_MID, 0, 0);

    model.editor.previous =
        CreateButton(owner, model.editor.panel, tr("Previous"), PreviousPageEvent);
    lv_obj_set_size(model.editor.previous, 84, 40);
    lv_obj_align(model.editor.previous, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    model.editor.previous_label =
        lv_obj_get_child(model.editor.previous, 0);

    model.editor.exit =
        CreateButton(owner, model.editor.panel, tr("Exit"), CancelEvent);
    lv_obj_set_size(model.editor.exit, 84, 40);
    lv_obj_align(model.editor.exit, LV_ALIGN_BOTTOM_MID, 0, 0);
    model.editor.exit_label =
        lv_obj_get_child(model.editor.exit, 0);

    model.editor.next =
        CreateButton(owner, model.editor.panel, tr("Next"), NextPageEvent);
    lv_obj_set_size(model.editor.next, 84, 40);
    lv_obj_align(model.editor.next, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    model.editor.next_label = lv_obj_get_child(model.editor.next, 0);

    lv_obj_add_flag(model.editor.panel, LV_OBJ_FLAG_HIDDEN);
    SetEditorPage(owner, ALARM_PAGE_HOME);
}

void AlarmView::begin(lv_obj_t *screen, AppEventSink &events)
{
    auto &model = service_.state();
    model.events = &events;
    InitEditorUi(service_, screen);
    alarm_ringing_begin(service_, screen);
}

void AlarmView::hide()
{
    auto &model = service_.state();
    if (model.editor.panel)
        lv_obj_add_flag(model.editor.panel, LV_OBJ_FLAG_HIDDEN);
    alarm_ringing_hide(service_);
}

void AlarmView::enter(const DateTime &now, bool resume)
{
    auto &model = service_.state();
    if (!resume)
    {
        memcpy(model.edit_alarms, model.alarms, sizeof(model.edit_alarms));
        memcpy(
            model.edit_alarm_sound_paths, model.alarm_sound_paths,
            sizeof(model.edit_alarm_sound_paths));
        model.selected_alarm = 0;
    }
    SetMatrixChecked(model.editor.slot_matrix, kAlarmCount, model.selected_alarm);
    LoadEditorAlarm(service_, model.selected_alarm);
    UpdateUpcoming(service_, now);
    SetEditorPage(service_, resume ? model.editor_page : ALARM_PAGE_HOME);
}

void AlarmView::showEditor()
{
    auto &model = service_.state();
    if (model.editor.panel)
        lv_obj_clear_flag(model.editor.panel, LV_OBJ_FLAG_HIDDEN);
}

void AlarmView::showRinging(size_t alarm_index)
{
    alarm_ringing_show(service_, alarm_index);
}

void AlarmView::updateRinging(size_t alarm_index, uint32_t elapsed_ms)
{
    alarm_ringing_update(service_, alarm_index, elapsed_ms);
}

void AlarmView::refreshLanguage()
{
    auto &model = service_.state();
    UpdateLanguageMaps(service_);
    if (!model.editor.panel)
        return;

    lv_buttonmatrix_set_map(model.editor.slot_matrix, model.slot_map);
    lv_buttonmatrix_set_map(model.editor.enabled_matrix, model.enabled_map);
    lv_buttonmatrix_set_map(model.editor.time_matrix, model.time_map);
    lv_buttonmatrix_set_map(model.editor.days_matrix, model.days_map);
    lv_buttonmatrix_set_map(
        model.editor.options_matrix, model.options_map);
    lv_buttonmatrix_set_map(
        model.editor.label_matrix, model.label_map);
    lv_label_set_text(model.editor.home_alarm_label, tr("Alarm"));
    lv_label_set_text(model.editor.home_timer_label, tr("Timer"));
    lv_label_set_text(model.editor.save_label, tr("Save"));
    lv_label_set_text(model.editor.previous_label, tr("Previous"));
    lv_label_set_text(model.editor.exit_label, tr("Exit"));
    lv_label_set_text(model.editor.next_label, tr("Next"));
    alarm_ringing_refresh_language(service_);
    model.editor.sound_selector.refreshLanguage();
    UpdateOptionsMatrix(service_);
    UpdateLabelValue(service_);
    SetEditorPage(service_, model.editor_page);
    UpdateSummary(service_);
}
