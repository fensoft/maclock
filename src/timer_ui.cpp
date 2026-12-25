#include "ui/navigation.h"
#include "checked_preferences.h"
#include "timer_ui.h"
#include "audio_volume.h"
#include "localization.h"

#include <Arduino.h>
#include <stdio.h>

LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_48);

namespace
{
struct TimerUi
{
    lv_obj_t *panel;
    lv_obj_t *adjustments;
    lv_obj_t *countdown;
    lv_obj_t *status;
    lv_obj_t *stop_button;
    lv_obj_t *finished_panel;
    lv_obj_t *title;
    lv_obj_t *start_label;
    lv_obj_t *stop_label;
    lv_obj_t *back_label;
    lv_obj_t *finished_title;
    lv_obj_t *dismiss_label;
    lv_obj_t *finished_help;
};

} // namespace

struct TimerService::State
{
    Preferences *preferences = nullptr;
    bool active = false;
    bool finished_pending = false;
    uint32_t end_ms = 0;
    uint32_t last_ui_seconds = UINT32_MAX;
    uint16_t selected_minutes = 25;
    char sound_path[SOUND_SELECTOR_PATH_MAX] = "/quack.mp3";
    uint8_t volume = kDefaultAudioVolumeIndex;
    TimerUi ui = {};
    TimerView *view = nullptr;
    AppEventSink *events = nullptr;
};

namespace
{

static const char *g_adjustment_map[] = {
    "-10", "-1", "+1", "+10", ""};

static void FormatSeconds(uint32_t total_seconds,
                          char *text,
                          size_t text_size)
{
    const uint32_t minutes = total_seconds / 60;
    const uint32_t seconds = total_seconds % 60;
    snprintf(text, text_size, "%02lu:%02lu",
             (unsigned long)minutes,
             (unsigned long)seconds);
}

static void SetCountdownSeconds(TimerService &owner, uint32_t total_seconds)
{
    auto &model = owner.state();
    if (total_seconds == model.last_ui_seconds)
        return;

    char countdown[12];
    FormatSeconds(total_seconds, countdown, sizeof(countdown));
    lv_label_set_text(model.ui.countdown, countdown);
    model.last_ui_seconds = total_seconds;
}

static void StartSelectedTimer(TimerService &owner)
{
    auto &model = owner.state();
    owner.start(model.selected_minutes);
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

static lv_obj_t *CreateButton(TimerService &owner, lv_obj_t *parent,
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

static void StyleAdjustmentMatrix(lv_obj_t *matrix)
{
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
    lv_obj_set_style_bg_color(matrix, lv_color_black(), pressed_items);
    lv_obj_set_style_text_color(matrix, lv_color_white(), pressed_items);
}

static void AdjustMinutes(TimerService &owner, int delta)
{
    auto &model = owner.state();
    if (model.active)
        return;

    int minutes = (int)model.selected_minutes + delta;
    if (minutes < 1)
        minutes = 1;
    if (minutes > 99)
        minutes = 99;
    model.selected_minutes = (uint16_t)minutes;
    SetCountdownSeconds(owner, (uint32_t)model.selected_minutes * 60U);
}

static void AdjustmentEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    const uint32_t selected =
        lv_buttonmatrix_get_selected_button(model.ui.adjustments);
    switch (selected)
    {
    case 0:
        AdjustMinutes(owner, -10);
        break;
    case 1:
        AdjustMinutes(owner, -1);
        break;
    case 2:
        AdjustMinutes(owner, 1);
        break;
    case 3:
        AdjustMinutes(owner, 10);
        break;
    default:
        break;
    }
}

static void finish_editor(TimerService &owner, navigation::Exit action)
{
    auto &model = owner.state();
    const auto exit = navigation::leaveEditor(UiState::TimerEditor, action);
    if (exit.commit)
    {
        StartSelectedTimer(owner);
    }
    if (model.events)
        model.events->requestState(exit.next);
}

static void StartEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Save);
}

static void StopEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    model.active = false;
    model.finished_pending = false;
    if (model.view)
        model.view->enter(millis());
}

static void BackEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Back);
}

static void DismissEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    if (model.events)
        model.events->dismissTimer();
}

static void InitTimerPanel(TimerService &owner, lv_obj_t *screen)
{
    auto &model = owner.state();
    model.ui.panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        model.ui.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(model.ui.panel, 292, 208);
    lv_obj_center(model.ui.panel);
    lv_obj_set_style_bg_color(model.ui.panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(model.ui.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(model.ui.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(model.ui.panel, 3, 0);
    lv_obj_set_style_radius(model.ui.panel, 0, 0);
    lv_obj_set_style_pad_all(model.ui.panel, 8, 0);

    model.ui.title = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.title, tr("Timer"));
    lv_obj_set_style_text_font(model.ui.title, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.title, LV_ALIGN_TOP_MID, 0, 0);

    model.ui.countdown = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.countdown, "25:00");
    lv_obj_set_style_text_font(
        model.ui.countdown, &lv_font_chicago_48, 0);
    lv_obj_align(model.ui.countdown, LV_ALIGN_TOP_MID, 0, 13);

    model.ui.status = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.status, tr("Adjust duration"));
    lv_obj_set_style_text_font(
        model.ui.status, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.status, LV_ALIGN_TOP_MID, 0, 64);

    model.ui.adjustments = lv_buttonmatrix_create(model.ui.panel);
    lv_buttonmatrix_set_map(
        model.ui.adjustments, g_adjustment_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.ui.adjustments, LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(model.ui.adjustments, 260, 60);
    lv_obj_align(
        model.ui.adjustments, LV_ALIGN_TOP_MID, 0, 80);
    StyleAdjustmentMatrix(model.ui.adjustments);
    lv_obj_add_event_cb(
        model.ui.adjustments,
        AdjustmentEvent,
        LV_EVENT_VALUE_CHANGED,
        &owner);

    lv_obj_t *start =
        CreateButton(owner, model.ui.panel, tr("Start"), StartEvent);
    model.ui.start_label = lv_obj_get_child(start, 0);
    lv_obj_set_size(start, 84, 40);
    lv_obj_align(start, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    model.ui.stop_button =
        CreateButton(owner, model.ui.panel, tr("Stop"), StopEvent);
    model.ui.stop_label = lv_obj_get_child(model.ui.stop_button, 0);
    lv_obj_set_size(model.ui.stop_button, 84, 40);
    lv_obj_align(model.ui.stop_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t *back =
        CreateButton(owner, model.ui.panel, tr("Back"), BackEvent);
    model.ui.back_label = lv_obj_get_child(back, 0);
    lv_obj_set_size(back, 84, 40);
    lv_obj_align(back, LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    lv_obj_add_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

static void InitFinishedPanel(TimerService &owner, lv_obj_t *screen)
{
    auto &model = owner.state();
    model.ui.finished_panel = lv_obj_create(screen);
    lv_obj_remove_flag(
        model.ui.finished_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(model.ui.finished_panel, 286, 200);
    lv_obj_center(model.ui.finished_panel);
    lv_obj_set_style_bg_color(
        model.ui.finished_panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(
        model.ui.finished_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(
        model.ui.finished_panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(model.ui.finished_panel, 3, 0);
    lv_obj_set_style_radius(model.ui.finished_panel, 0, 0);
    lv_obj_set_style_pad_all(model.ui.finished_panel, 8, 0);

    model.ui.finished_title = lv_label_create(model.ui.finished_panel);
    lv_label_set_text(model.ui.finished_title, tr("Timer Complete"));
    lv_obj_set_style_text_font(model.ui.finished_title, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.finished_title, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *countdown = lv_label_create(model.ui.finished_panel);
    lv_label_set_text(countdown, "00:00");
    lv_obj_set_style_text_font(countdown, &lv_font_chicago_48, 0);
    lv_obj_align(countdown, LV_ALIGN_TOP_MID, 0, 25);

    lv_obj_t *dismiss =
        CreateButton(owner, model.ui.finished_panel, tr("Dismiss"), DismissEvent);
    model.ui.dismiss_label = lv_obj_get_child(dismiss, 0);
    lv_obj_set_size(dismiss, 260, 52);
    lv_obj_align(dismiss, LV_ALIGN_TOP_MID, 0, 91);

    model.ui.finished_help = lv_label_create(model.ui.finished_panel);
    lv_label_set_text(
        model.ui.finished_help,
        tr("Press Clock or Alarm to dismiss"));
    lv_obj_set_style_text_font(model.ui.finished_help, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.finished_help, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_add_flag(model.ui.finished_panel, LV_OBJ_FLAG_HIDDEN);
}
}

TimerService::State &TimerService::state()
{
    if (!state_)
        state_ = new State();
    return *state_;
}

void TimerService::begin(Preferences &preferences)
{
    auto &model = state();
    model.preferences = &preferences;
    const uint16_t saved_minutes =
        preferences.getUShort("timer_minutes", 25);
    model.selected_minutes =
        saved_minutes >= 1 && saved_minutes <= 1440
            ? saved_minutes
            : 25;
    const uint8_t saved_volume =
        preferences.getUChar(
            "timer_volume", kDefaultAudioVolumeIndex);
    model.volume =
        saved_volume < kAudioVolumeLevelCount
            ? saved_volume
            : kDefaultAudioVolumeIndex;
    const String saved_sound =
        preferences.getString("timer_sound", "/quack.mp3");
    strlcpy(
        model.sound_path, saved_sound.c_str(),
        sizeof(model.sound_path));
}

void TimerService::update(uint32_t now_ms)
{
    auto &model = state();
    if (model.active &&
        (int32_t)(now_ms - model.end_ms) >= 0)
    {
        model.active = false;
        model.finished_pending = true;
    }
}

bool TimerService::takeFinished()
{
    auto &model = state();
    if (!model.finished_pending)
        return false;
    model.finished_pending = false;
    return true;
}

bool TimerService::active() const
{
    auto &model = *state_;
    return model.active;
}

uint32_t TimerService::remainingSeconds(uint32_t now_ms) const
{
    auto &model = *state_;
    if (!model.active ||
        (int32_t)(now_ms - model.end_ms) >= 0)
    {
        return 0;
    }

    const uint32_t remaining_ms = model.end_ms - now_ms;
    return (remaining_ms + 999U) / 1000U;
}

void TimerService::formatRemaining(
    uint32_t now_ms, char *text, size_t text_size) const
{
    FormatSeconds(remainingSeconds(now_ms), text, text_size);
}

void TimerService::start(uint16_t minutes)
{
    auto &model = state();
    if (minutes < 1 || minutes > 1440)
        return;
    model.selected_minutes = minutes;
    const uint32_t duration_ms =
        static_cast<uint32_t>(minutes) * 60U * 1000U;
    model.end_ms = millis() + duration_ms;
    model.active = true;
    model.finished_pending = false;
}

void TimerService::cancel()
{
    auto &model = state();
    model.active = false;
    model.finished_pending = false;
    model.end_ms = 0;
}

bool TimerService::configure(
    uint16_t minutes, const char *sound_path, uint8_t volume)
{
    auto &model = state();
    if (minutes < 1 || minutes > 1440 ||
        !sound_path || !sound_path[0] ||
        volume >= kAudioVolumeLevelCount)
    {
        return false;
    }

    model.selected_minutes = minutes;
    model.volume = volume;
    strlcpy(
        model.sound_path,
        SoundSelector::preferencePath(sound_path, "/quack.mp3"),
        sizeof(model.sound_path));
    if (model.preferences)
    {
        return ChangedPreferences(*model.preferences).putUShort("timer_minutes", model.selected_minutes) == 2 &&
               ChangedPreferences(*model.preferences).putUChar("timer_volume", model.volume) == 1 &&
               ChangedPreferences(*model.preferences).putString("timer_sound", model.sound_path) ==
                   strlen(model.sound_path);
    }
    return true;
}

uint16_t TimerService::selectedMinutes() const
{
    auto &model = *state_;
    return model.selected_minutes;
}

const char *TimerService::soundPreference() const
{
    return state_->sound_path;
}

const char *TimerService::soundPath() const
{
    auto &model = *state_;
    return SoundSelector::resolvePath(
        model.sound_path, "/quack.mp3");
}

uint8_t TimerService::volume() const
{
    auto &model = *state_;
    return audio_volume_from_index(model.volume);
}

uint8_t TimerService::volumeIndex() const
{
    auto &model = *state_;
    return model.volume < kAudioVolumeLevelCount
               ? model.volume
               : kDefaultAudioVolumeIndex;
}

void TimerView::begin(lv_obj_t *screen, AppEventSink &events)
{
    auto &model = service_.state();
    service_.state();
    model.view = this;
    model.events = &events;
    InitTimerPanel(service_, screen);
    InitFinishedPanel(service_, screen);
}

void TimerView::hide()
{
    auto &model = service_.state();
    if (model.ui.panel)
        lv_obj_add_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
    if (model.ui.finished_panel)
        lv_obj_add_flag(model.ui.finished_panel, LV_OBJ_FLAG_HIDDEN);
}

void TimerView::enter(uint32_t now_ms)
{
    auto &model = service_.state();
    model.last_ui_seconds = UINT32_MAX;
    if (service_.active())
    {
        SetCountdownSeconds(service_, service_.remainingSeconds(now_ms));
        lv_label_set_text(model.ui.status, tr("Running in background"));
        lv_obj_clear_flag(
            model.ui.stop_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(
            model.ui.adjustments, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        SetCountdownSeconds(service_,
            (uint32_t)model.selected_minutes * 60U);
        lv_label_set_text(model.ui.status, tr("Adjust duration"));
        lv_obj_add_flag(
            model.ui.stop_button, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(
            model.ui.adjustments, LV_OBJ_FLAG_HIDDEN);
    }
}

void TimerView::show(uint32_t now_ms)
{
    auto &model = service_.state();
    if (!model.ui.panel)
        return;

    if (service_.active())
    {
        SetCountdownSeconds(service_, service_.remainingSeconds(now_ms));
    }
    else
    {
        SetCountdownSeconds(service_,
            (uint32_t)model.selected_minutes * 60U);
    }
    lv_obj_clear_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

void TimerView::showFinished()
{
    auto &model = service_.state();
    if (model.ui.finished_panel)
    {
        lv_obj_clear_flag(
            model.ui.finished_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

void TimerView::refreshLanguage()
{
    auto &model = service_.state();
    if (!model.ui.panel)
        return;
    lv_label_set_text(model.ui.title, tr("Timer"));
    lv_label_set_text(model.ui.start_label, tr("Start"));
    lv_label_set_text(model.ui.stop_label, tr("Stop"));
    lv_label_set_text(model.ui.back_label, tr("Back"));
    lv_label_set_text(model.ui.finished_title, tr("Timer Complete"));
    lv_label_set_text(model.ui.dismiss_label, tr("Dismiss"));
    lv_label_set_text(
        model.ui.finished_help,
        tr("Press Clock or Alarm to dismiss"));
    lv_label_set_text(
        model.ui.status,
        tr(service_.active()
               ? "Running in background"
               : "Adjust duration"));
}
