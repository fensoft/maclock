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
    lv_obj_t *slots;
    lv_obj_t *adjustments;
    lv_obj_t *name_button;
    lv_obj_t *start_button;
    lv_obj_t *finished_name;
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

struct Countdown
{
    uint16_t minutes = 25;
    char sound[SOUND_SELECTOR_PATH_MAX] = "/quack.mp3";
    char label[kTimerLabelMaxLength + 1] = "";
    uint8_t volume = kDefaultAudioVolumeIndex;
    bool active = false;
    uint32_t end_ms = 0;
    uint32_t paused_ms = 0;
};

// Retain the original first slot's keys, all within the NVS 15-byte limit.
struct TimerKeys { const char *minutes, *volume, *sound, *label; };
constexpr TimerKeys keys[kTimerCount] = {
    {"timer_minutes", "timer_volume", "timer_sound", "timer_label"},
    {"timer2_minutes", "timer2_volume", "timer2_sound", "timer2_label"},
    {"timer3_minutes", "timer3_volume", "timer3_sound", "timer3_label"},
};
} // namespace

struct TimerService::State
{
    Preferences *preferences = nullptr;
    Countdown slots[kTimerCount];
    // A slot can be restarted while its last expiry is waiting behind
    // an alarm. Preserve the earliest unacknowledged expiry per slot.
    Countdown expired[kTimerCount];
    Countdown ringing;
    size_t finished_index = 0;
    size_t selected = 0;
    uint16_t draft_minutes = 25;
    char draft_label[kTimerLabelMaxLength + 1] = "";
    uint32_t last_ui_seconds = UINT32_MAX;
    uint32_t shown_seconds[kTimerCount] = {};
    bool showing_active = false;
    char slot_text[kTimerCount][24] = {};
    const char *slot_map[kTimerCount + 1] = {};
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

static void UpdateSlots(TimerService &owner, uint32_t now_ms, bool force)
{
    auto &model = owner.state();
    bool changed = false;
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        const auto seconds = owner.remainingSeconds(now_ms, i);
        if (!force && seconds == model.shown_seconds[i])
            continue;
        model.shown_seconds[i] = seconds;
        if (seconds)
        {
            char value[12];
            FormatSeconds(seconds, value, sizeof(value));
            snprintf(model.slot_text[i], sizeof(model.slot_text[i]), "%u: %s", unsigned(i + 1), value);
        }
        else
            snprintf(model.slot_text[i], sizeof(model.slot_text[i]), "%s %u", tr("Timer"), unsigned(i + 1));
        model.slot_map[i] = model.slot_text[i];
        changed = true;
    }
    model.slot_map[kTimerCount] = "";
    if (changed && model.ui.slots)
        lv_obj_invalidate(model.ui.slots);
}

static void UpdateTitle(TimerService::State &model)
{
    char title[64];
    snprintf(title, sizeof(title), "%s %u%s%s", tr("Timer"), unsigned(model.selected + 1),
             model.draft_label[0] ? " - " : "", model.draft_label);
    lv_label_set_text(model.ui.title, title);
}

static void SlotEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    const auto index = lv_buttonmatrix_get_selected_button(model.ui.slots);
    if (index < kTimerCount && model.selected != index)
    {
        model.selected = index;
        model.view->enter(millis());
    }
}

static void NameEvent(lv_event_t *event)
{
    auto &owner = *static_cast<TimerService *>(lv_event_get_user_data(event));
    auto &model = owner.state();
    const char *names[] = {tr("Tea"), tr("Cooking"), tr("Work"), tr("Medicine"), ""};
    size_t next = 0;
    for (size_t i = 0; i + 1 < sizeof(names) / sizeof(*names); ++i)
        if (!strcmp(model.draft_label, names[i]))
            next = i + 1;
    strlcpy(model.draft_label, names[next], sizeof(model.draft_label));
    UpdateTitle(model);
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
    if (owner.active(model.selected))
        return;

    int minutes = (int)model.draft_minutes + delta;
    if (minutes < 1)
        minutes = 1;
    if (minutes > 1440)
        minutes = 1440;
    model.draft_minutes = (uint16_t)minutes;
    SetCountdownSeconds(owner, (uint32_t)model.draft_minutes * 60U);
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
        const size_t i = model.selected;
        if (!owner.configure(model.draft_minutes, owner.soundPreference(i),
                             owner.volumeIndex(i), i, model.draft_label))
        {
            lv_label_set_text(model.ui.title, tr("Save failed"));
            return;
        }
        owner.start(model.draft_minutes, i);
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
    owner.cancel(model.selected);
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

    UpdateSlots(owner, millis(), true);
    model.ui.slots = lv_buttonmatrix_create(model.ui.panel);
    lv_buttonmatrix_set_map(model.ui.slots, model.slot_map);
    lv_buttonmatrix_set_button_ctrl_all(model.ui.slots, LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_buttonmatrix_set_button_ctrl_all(model.ui.slots, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_one_checked(model.ui.slots, true);
    lv_obj_set_size(model.ui.slots, 268, 32);
    lv_obj_align(model.ui.slots, LV_ALIGN_TOP_MID, 0, 0);
    StyleAdjustmentMatrix(model.ui.slots);
    const auto checked = lv_style_selector_t(LV_PART_ITEMS) | lv_style_selector_t(LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(model.ui.slots, lv_color_black(), checked);
    lv_obj_set_style_text_color(model.ui.slots, lv_color_white(), checked);
    lv_obj_add_event_cb(model.ui.slots, SlotEvent, LV_EVENT_VALUE_CHANGED, &owner);

    model.ui.title = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.title, tr("Timer"));
    lv_obj_set_style_text_font(model.ui.title, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.title, LV_ALIGN_TOP_MID, 0, 36);

    model.ui.countdown = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.countdown, "25:00");
    lv_obj_set_style_text_font(
        model.ui.countdown, &lv_font_chicago_48, 0);
    lv_obj_align(model.ui.countdown, LV_ALIGN_TOP_MID, 0, 48);

    model.ui.status = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.status, tr("Adjust duration"));
    lv_obj_set_style_text_font(
        model.ui.status, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.status, LV_ALIGN_TOP_MID, 0, 112);

    model.ui.adjustments = lv_buttonmatrix_create(model.ui.panel);
    lv_buttonmatrix_set_map(
        model.ui.adjustments, g_adjustment_map);
    lv_buttonmatrix_set_button_ctrl_all(
        model.ui.adjustments, LV_BUTTONMATRIX_CTRL_CLICK_TRIG);
    lv_obj_set_size(model.ui.adjustments, 268, 37);
    lv_obj_align(
        model.ui.adjustments, LV_ALIGN_TOP_MID, 0, 103);
    StyleAdjustmentMatrix(model.ui.adjustments);
    lv_obj_add_event_cb(
        model.ui.adjustments,
        AdjustmentEvent,
        LV_EVENT_VALUE_CHANGED,
        &owner);

    lv_obj_t *start =
        CreateButton(owner, model.ui.panel, tr("Start"), StartEvent);
    model.ui.start_button = start;
    model.ui.start_label = lv_obj_get_child(start, 0);
    lv_obj_set_size(start, 84, 40);
    lv_obj_align(start, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    model.ui.name_button = CreateButton(owner, model.ui.panel, tr("Label"), NameEvent);
    lv_obj_set_size(model.ui.name_button, 84, 40);
    lv_obj_align(model.ui.name_button, LV_ALIGN_BOTTOM_MID, 0, 0);

    model.ui.stop_button =
        CreateButton(owner, model.ui.panel, tr("Stop"), StopEvent);
    model.ui.stop_label = lv_obj_get_child(model.ui.stop_button, 0);
    lv_obj_set_size(model.ui.stop_button, 84, 40);
    lv_obj_align(model.ui.stop_button, LV_ALIGN_BOTTOM_LEFT, 0, 0);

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

    model.ui.finished_name = lv_label_create(model.ui.finished_panel);
    lv_obj_set_style_text_font(model.ui.finished_name, &lv_font_chicago_8, 0);
    lv_obj_align(model.ui.finished_name, LV_ALIGN_TOP_MID, 0, 17);

    lv_obj_t *countdown = lv_label_create(model.ui.finished_panel);
    lv_label_set_text(countdown, "00:00");
    lv_obj_set_style_text_font(countdown, &lv_font_chicago_48, 0);
    lv_obj_align(countdown, LV_ALIGN_TOP_MID, 0, 32);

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
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        auto &slot = model.slots[i];
        slot = Countdown();
        model.expired[i] = Countdown();
        const auto minutes = preferences.getUShort(keys[i].minutes, slot.minutes);
        if (minutes >= 1 && minutes <= 1440)
            slot.minutes = minutes;
        const auto volume = preferences.getUChar(keys[i].volume, slot.volume);
        if (volume < kAudioVolumeLevelCount)
            slot.volume = volume;
        const auto sound = preferences.getString(keys[i].sound, "/quack.mp3");
        strlcpy(slot.sound, sound.c_str(), sizeof(slot.sound));
        const auto name = preferences.getString(keys[i].label, "");
        strlcpy(slot.label, name.c_str(), sizeof(slot.label));
    }
}

void TimerService::update(uint32_t now_ms)
{
    auto &model = state();
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        auto &slot = model.slots[i];
        if (slot.active && !slot.paused_ms && static_cast<int32_t>(now_ms - slot.end_ms) >= 0)
        {
            if (!model.expired[i].active) model.expired[i] = slot;
            slot.active = false;
        }
    }
}

bool TimerService::takeFinished()
{
    auto &model = state();
    size_t next = kTimerCount;
    // A transfer or an alarm can delay several expirations. Compare the
    // wrap-safe deadlines, leaving ties in ascending slot order.
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        const auto &slot = model.expired[i];
        if (slot.active && (next == kTimerCount ||
            static_cast<int32_t>(slot.end_ms - model.expired[next].end_ms) < 0))
            next = i;
    }
    if (next == kTimerCount)
        return false;
    model.finished_index = next;
    // Starting the same slot again must not rename or change a ringing alert.
    model.ringing = model.expired[next];
    model.expired[next].active = false;
    return true;
}

size_t TimerService::finishedIndex() const { return state_->finished_index; }
const char *TimerService::finishedSound() const
{
    return SoundSelector::resolvePath(state_->ringing.sound, "/quack.mp3");
}
uint8_t TimerService::finishedVolume() const
{
    return audio_volume_from_index(state_->ringing.volume);
}

bool TimerService::active(size_t index) const
{
    return index < kTimerCount && state_->slots[index].active;
}

bool TimerService::paused(size_t index) const
{
    return active(index) && state_->slots[index].paused_ms;
}

void TimerService::togglePause(size_t index, uint32_t now_ms)
{
    if (!active(index)) return;
    auto &slot = state_->slots[index];
    if (slot.paused_ms)
    {
        slot.end_ms = now_ms + slot.paused_ms;
        slot.paused_ms = 0;
    }
    else if (static_cast<int32_t>(slot.end_ms - now_ms) > 0)
        slot.paused_ms = slot.end_ms - now_ms;
}

uint32_t TimerService::remainingSeconds(uint32_t now_ms, size_t index) const
{
    if (!active(index))
        return 0;
    if (paused(index)) return (state_->slots[index].paused_ms + 999U) / 1000U;
    const auto remaining = static_cast<int32_t>(state_->slots[index].end_ms - now_ms);
    return remaining > 0 ? (remaining + 999U) / 1000U : 0;
}

uint32_t TimerService::soonestRemaining(uint32_t now_ms) const
{
    uint32_t soonest = 0;
    for (size_t i = 0; i < kTimerCount; ++i)
    {
        if (paused(i)) continue;
        const auto remaining = remainingSeconds(now_ms, i);
        if (remaining && (!soonest || remaining < soonest))
            soonest = remaining;
    }
    return soonest;
}

void TimerService::formatRemaining(
    uint32_t now_ms, char *text, size_t text_size) const
{
    FormatSeconds(soonestRemaining(now_ms), text, text_size);
}

void TimerService::start(uint16_t minutes, size_t index, uint32_t now_ms)
{
    if (minutes < 1 || minutes > 1440 || index >= kTimerCount)
        return;
    auto &slot = state().slots[index];
    slot.minutes = minutes;
    slot.paused_ms = 0;
    slot.end_ms = now_ms + static_cast<uint32_t>(minutes) * 60000U;
    slot.active = true;
}

void TimerService::cancel(size_t index)
{
    if (index >= kTimerCount)
        return;
    auto &slot = state().slots[index];
    slot.active = false;
    state_->expired[index].active = false;
    slot.end_ms = 0;
    slot.paused_ms = 0;
}

bool TimerService::configure(uint16_t minutes, const char *sound_path, uint8_t volume,
                             size_t index, const char *label)
{
    if (index >= kTimerCount || minutes < 1 || minutes > 1440 ||
        !sound_path || !sound_path[0] || strlen(sound_path) >= SOUND_SELECTOR_PATH_MAX ||
        volume >= kAudioVolumeLevelCount || (label && strlen(label) > kTimerLabelMaxLength))
        return false;
    auto &model = state();
    auto next = model.slots[index];
    next.minutes = minutes;
    next.volume = volume;
    strlcpy(next.sound, SoundSelector::preferencePath(sound_path, "/quack.mp3"), sizeof(next.sound));
    if (label)
        strlcpy(next.label, label, sizeof(next.label));
    if (model.preferences)
    {
        const auto &key = keys[index];
        ChangedPreferences preferences(*model.preferences);
        if (preferences.putUShort(key.minutes, next.minutes) != 2 ||
            preferences.putUChar(key.volume, next.volume) != 1 ||
            !savePreferenceText(*model.preferences, key.sound, next.sound) ||
            !savePreferenceText(*model.preferences, key.label, next.label))
            return false;
    }
    model.slots[index] = next;
    return true;
}

uint16_t TimerService::selectedMinutes(size_t index) const
{
    return index < kTimerCount ? state_->slots[index].minutes : 25;
}

const char *TimerService::label(size_t index) const
{
    return index < kTimerCount ? state_->slots[index].label : "";
}

const char *TimerService::soundPreference(size_t index) const
{
    return index < kTimerCount ? state_->slots[index].sound : "/quack.mp3";
}

const char *TimerService::soundPath(size_t index) const
{
    return SoundSelector::resolvePath(soundPreference(index), "/quack.mp3");
}

uint8_t TimerService::volume(size_t index) const
{
    return audio_volume_from_index(volumeIndex(index));
}

uint8_t TimerService::volumeIndex(size_t index) const
{
    return index < kTimerCount ? state_->slots[index].volume : kDefaultAudioVolumeIndex;
}

void TimerView::begin(lv_obj_t *screen, AppEventSink &events)
{
    auto &model = service_.state();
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

void TimerView::enter(uint32_t now_ms, bool resume)
{
    auto &model = service_.state();
    const auto index = model.selected;
    model.last_ui_seconds = UINT32_MAX;
    if (!resume || model.showing_active || service_.active(index))
    {
        model.draft_minutes = service_.selectedMinutes(index);
        strlcpy(model.draft_label, service_.label(index), sizeof(model.draft_label));
    }
    model.showing_active = service_.active(index);
    UpdateTitle(model);
    UpdateSlots(service_, now_ms, true);
    lv_buttonmatrix_clear_button_ctrl_all(model.ui.slots, LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_button_ctrl(model.ui.slots, index, LV_BUTTONMATRIX_CTRL_CHECKED);
    lv_buttonmatrix_set_selected_button(model.ui.slots, index);
    for (auto *control : {model.ui.start_button, model.ui.name_button, model.ui.adjustments})
        lv_obj_set_flag(control, LV_OBJ_FLAG_HIDDEN, model.showing_active);
    lv_obj_set_flag(model.ui.stop_button, LV_OBJ_FLAG_HIDDEN, !model.showing_active);
    lv_obj_set_flag(model.ui.status, LV_OBJ_FLAG_HIDDEN, !model.showing_active);
    lv_label_set_text(model.ui.status, tr(service_.paused(index) ? "Pause" : "Running in background"));
}

void TimerView::show(uint32_t now_ms)
{
    auto &model = service_.state();
    if (!model.ui.panel)
        return;

    if (service_.active(model.selected) != model.showing_active)
        enter(now_ms);
    UpdateSlots(service_, now_ms, false);
    SetCountdownSeconds(service_, model.showing_active
        ? service_.remainingSeconds(now_ms, model.selected)
        : uint32_t(model.draft_minutes) * 60U);
    lv_obj_clear_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

void TimerView::showFinished()
{
    auto &model = service_.state();
    if (model.ui.finished_panel)
    {
        char title[64];
        snprintf(title, sizeof(title), "%s %u%s%s", tr("Timer"), unsigned(model.finished_index + 1),
                 model.ringing.label[0] ? " - " : "", model.ringing.label);
        lv_label_set_text(model.ui.finished_name, title);
        lv_obj_clear_flag(
            model.ui.finished_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

void TimerView::refreshLanguage()
{
    auto &model = service_.state();
    if (!model.ui.panel)
        return;
    UpdateSlots(service_, millis(), true);
    UpdateTitle(model);
    lv_label_set_text(lv_obj_get_child(model.ui.name_button, 0), tr("Label"));
    lv_label_set_text(model.ui.start_label, tr("Start"));
    lv_label_set_text(model.ui.stop_label, tr("Stop"));
    lv_label_set_text(model.ui.back_label, tr("Back"));
    lv_label_set_text(model.ui.finished_title, tr("Timer Complete"));
    lv_label_set_text(model.ui.dismiss_label, tr("Dismiss"));
    lv_label_set_text(
        model.ui.finished_help,
        tr("Press Clock or Alarm to dismiss"));
    lv_label_set_text(model.ui.status, tr(service_.paused(model.selected) ? "Pause" : "Running in background"));
}
