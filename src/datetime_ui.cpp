#include "ui/navigation.h"
#include "datetime_ui.h"
#include "localization.h"

LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_32);

struct DateTimeUi
{
    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *time_row;
    lv_obj_t *date_row;
    lv_obj_t *hour;
    lv_obj_t *minute;
    lv_obj_t *second;
    lv_obj_t *day;
    lv_obj_t *month;
    lv_obj_t *year;
    lv_obj_t *date_sep1;
    lv_obj_t *date_sep2;
    lv_obj_t *plus_btn;
    lv_obj_t *minus_btn;
    lv_obj_t *save_btn;
    lv_obj_t *cancel_btn;
    lv_obj_t *active_spinbox;
    lv_obj_t *save_label;
    lv_obj_t *cancel_label;
};

struct DateTimeEditor::State
{
    DateTimeUi ui = {};
    lv_obj_t *spinboxes[6] = {};
    uint8_t spinbox_digits[6] = {};
    int32_t spinbox_min[6] = {};
    int32_t spinbox_max[6] = {};
    int spinbox_count = 0;
    lv_style_t spinbox_style;
    lv_style_t spinbox_style_active;
    lv_style_t button_style;
    lv_style_t button_style_pressed;
    UiDateFormat date_format = UI_DATE_FORMAT_DMY;
    AppEventSink *events = nullptr;
};

static void update_date_order(DateTimeEditor &owner)
{
    auto &model = owner.state();
    if (!model.ui.date_row || !model.ui.date_sep1 ||
        !model.ui.date_sep2)
    {
        return;
    }

    const char *separator =
        model.date_format == UI_DATE_FORMAT_YMD ? "-" : "/";
    lv_label_set_text(model.ui.date_sep1, separator);
    lv_label_set_text(model.ui.date_sep2, separator);

    lv_obj_t *ordered[5] = {};
    switch (model.date_format)
    {
    case UI_DATE_FORMAT_MDY:
        ordered[0] = lv_obj_get_parent(model.ui.month);
        ordered[1] = model.ui.date_sep1;
        ordered[2] = lv_obj_get_parent(model.ui.day);
        ordered[3] = model.ui.date_sep2;
        ordered[4] = lv_obj_get_parent(model.ui.year);
        break;
    case UI_DATE_FORMAT_YMD:
        ordered[0] = lv_obj_get_parent(model.ui.year);
        ordered[1] = model.ui.date_sep1;
        ordered[2] = lv_obj_get_parent(model.ui.month);
        ordered[3] = model.ui.date_sep2;
        ordered[4] = lv_obj_get_parent(model.ui.day);
        break;
    default:
        ordered[0] = lv_obj_get_parent(model.ui.day);
        ordered[1] = model.ui.date_sep1;
        ordered[2] = lv_obj_get_parent(model.ui.month);
        ordered[3] = model.ui.date_sep2;
        ordered[4] = lv_obj_get_parent(model.ui.year);
        break;
    }

    for (int32_t i = 0; i < 5; ++i)
        lv_obj_move_to_index(ordered[i], i);
}

static void select_last_digit(DateTimeEditor &owner, lv_obj_t *spinbox)
{
    auto &model = owner.state();
    for (int i = 0; i < model.spinbox_count; ++i)
    {
        if (model.spinboxes[i] == spinbox)
        {
            lv_spinbox_set_step(spinbox, 1);
            lv_spinbox_set_cursor_pos(spinbox, model.spinbox_digits[i] - 1);
            break;
        }
    }
}

static void spinbox_focus_event(lv_event_t *e)
{
    auto &owner = *static_cast<DateTimeEditor *>(lv_event_get_user_data(e));
    auto &model = owner.state();
    lv_obj_t *target = static_cast<lv_obj_t *>(lv_event_get_current_target(e));
    lv_obj_t *spinbox = static_cast<lv_obj_t *>(lv_obj_get_user_data(target));
    if (!spinbox)
        spinbox = target;
    model.ui.active_spinbox = spinbox;
    for (int i = 0; i < model.spinbox_count; ++i)
        lv_obj_clear_state(model.spinboxes[i], LV_STATE_CHECKED);
    if (model.ui.active_spinbox)
        lv_obj_add_state(model.ui.active_spinbox, LV_STATE_CHECKED);

    if (model.ui.active_spinbox)
        select_last_digit(owner, model.ui.active_spinbox);
}

static void plus_event(lv_event_t *e)
{
    auto &owner = *static_cast<DateTimeEditor *>(lv_event_get_user_data(e));
    auto &model = owner.state();
    if (!model.ui.active_spinbox)
        return;

    for (int i = 0; i < model.spinbox_count; ++i)
    {
        if (model.spinboxes[i] == model.ui.active_spinbox)
        {
            int32_t value = lv_spinbox_get_value(model.ui.active_spinbox);
            int32_t max_value = model.spinbox_max[i];
            if (value < max_value)
                lv_spinbox_set_value(model.ui.active_spinbox, value + 1);
            break;
        }
    }
    select_last_digit(owner, model.ui.active_spinbox);
}

static void minus_event(lv_event_t *e)
{
    auto &owner = *static_cast<DateTimeEditor *>(lv_event_get_user_data(e));
    auto &model = owner.state();
    if (!model.ui.active_spinbox)
        return;

    for (int i = 0; i < model.spinbox_count; ++i)
    {
        if (model.spinboxes[i] == model.ui.active_spinbox)
        {
            int32_t value = lv_spinbox_get_value(model.ui.active_spinbox);
            int32_t min_value = model.spinbox_min[i];
            if (value > min_value)
                lv_spinbox_set_value(model.ui.active_spinbox, value - 1);
            break;
        }
    }
    select_last_digit(owner, model.ui.active_spinbox);
}

static void finish_editor(DateTimeEditor &owner, navigation::Exit action)
{
    auto &model = owner.state();
    const auto exit = navigation::leaveEditor(UiState::SetDateTime, action);
    if (exit.commit)
    {
        int year = lv_spinbox_get_value(model.ui.year);
        int month = lv_spinbox_get_value(model.ui.month);
        int day = lv_spinbox_get_value(model.ui.day);
        int hour = lv_spinbox_get_value(model.ui.hour);
        int minute = lv_spinbox_get_value(model.ui.minute);
        int second = lv_spinbox_get_value(model.ui.second);
        if (model.events)
            model.events->adjustRtc(DateTime(year, month, day, hour, minute, second));
    }
    if (model.events)
        model.events->requestState(exit.next);
}

static void datetime_save_event(lv_event_t *event)
{
    auto &owner = *static_cast<DateTimeEditor *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Save);
}

static void datetime_cancel_event(lv_event_t *event)
{
    auto &owner = *static_cast<DateTimeEditor *>(lv_event_get_user_data(event));
    finish_editor(owner, navigation::Exit::Cancel);
}

static lv_obj_t *create_spinbox_column(DateTimeEditor &owner, lv_obj_t *parent, int min_value, int max_value, int digits, int init_value)
{
    auto &model = owner.state();
    lv_obj_t *col = lv_obj_create(parent);
    lv_obj_remove_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(col);
    lv_obj_set_size(col, 0, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 2, 0);
    lv_obj_set_style_pad_all(col, 0, 0);
    lv_obj_set_flex_grow(col, 1);

    lv_obj_t *spinbox = lv_spinbox_create(col);
    lv_obj_remove_style_all(spinbox);
    lv_spinbox_set_range(spinbox, min_value, max_value);
    lv_spinbox_set_digit_format(spinbox, digits, 0);
    lv_spinbox_set_value(spinbox, init_value);
    lv_spinbox_set_rollover(spinbox, true);
    lv_spinbox_set_step(spinbox, 1);
    lv_obj_set_size(spinbox, lv_pct(100), 30);
    lv_obj_set_style_text_font(spinbox, &lv_font_chicago_8, LV_PART_MAIN);
    lv_obj_set_style_text_font(spinbox, &lv_font_chicago_8, LV_PART_SELECTED);
    lv_obj_set_style_text_font(spinbox, &lv_font_chicago_8, LV_PART_ITEMS);
    lv_obj_set_style_text_letter_space(spinbox, 0, 0);
    lv_obj_set_style_text_line_space(spinbox, 0, 0);
    lv_obj_set_style_text_align(spinbox, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(spinbox, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(spinbox, 5, LV_PART_MAIN);
    lv_obj_set_style_pad_left(spinbox, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_right(spinbox, 2, LV_PART_MAIN);
    lv_obj_add_style(spinbox, &model.spinbox_style, LV_PART_MAIN);
    lv_obj_add_style(spinbox, &model.spinbox_style_active, LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(spinbox, LV_OPA_TRANSP, LV_PART_SELECTED);
    lv_obj_set_style_bg_opa(spinbox, LV_OPA_TRANSP, LV_PART_CURSOR);
    lv_obj_set_style_text_color(spinbox, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_text_opa(spinbox, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_text_color(spinbox, lv_color_black(), LV_PART_SELECTED);
    lv_obj_set_style_text_opa(spinbox, LV_OPA_COVER, LV_PART_SELECTED);
    lv_obj_set_style_text_color(spinbox, lv_color_black(), LV_PART_ITEMS);
    lv_obj_set_style_text_opa(spinbox, LV_OPA_COVER, LV_PART_ITEMS);
    lv_textarea_set_text_selection(spinbox, false);
    lv_obj_set_scrollbar_mode(spinbox, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(spinbox, spinbox_focus_event, LV_EVENT_PRESSED, &owner);
    lv_obj_add_event_cb(spinbox, spinbox_focus_event, LV_EVENT_CLICKED, &owner);
    lv_obj_add_event_cb(spinbox, spinbox_focus_event, LV_EVENT_FOCUSED, &owner);
    lv_obj_set_user_data(col, spinbox);
    lv_obj_add_event_cb(col, spinbox_focus_event, LV_EVENT_PRESSED, &owner);
    lv_obj_add_event_cb(col, spinbox_focus_event, LV_EVENT_CLICKED, &owner);

    return spinbox;
}

DateTimeEditor::State &DateTimeEditor::state()
{
    if (!state_)
        state_ = new State();
    return *state_;
}

void DateTimeEditor::begin(
    lv_obj_t *scr, AppEventSink &events)
{
    auto &model = state();
    model.events = &events;
    lv_style_init(&model.spinbox_style);
    lv_style_set_bg_color(&model.spinbox_style, lv_color_white());
    lv_style_set_bg_opa(&model.spinbox_style, LV_OPA_COVER);
    lv_style_set_border_color(&model.spinbox_style, lv_color_black());
    lv_style_set_border_width(&model.spinbox_style, 1);
    lv_style_set_text_color(&model.spinbox_style, lv_color_black());
    lv_style_set_text_opa(&model.spinbox_style, LV_OPA_COVER);
    lv_style_set_pad_all(&model.spinbox_style, 2);

    lv_style_init(&model.spinbox_style_active);
    lv_style_set_bg_color(&model.spinbox_style_active, lv_color_black());
    lv_style_set_bg_opa(&model.spinbox_style_active, LV_OPA_COVER);
    lv_style_set_text_color(&model.spinbox_style_active, lv_color_white());
    lv_style_set_border_color(&model.spinbox_style_active, lv_color_black());
    lv_style_set_border_width(&model.spinbox_style_active, 2);

    lv_style_init(&model.button_style);
    lv_style_set_bg_color(&model.button_style, lv_color_white());
    lv_style_set_bg_opa(&model.button_style, LV_OPA_COVER);
    lv_style_set_border_color(&model.button_style, lv_color_black());
    lv_style_set_border_width(&model.button_style, 1);
    lv_style_set_radius(&model.button_style, 4);
    lv_style_set_shadow_width(&model.button_style, 0);
    lv_style_set_outline_width(&model.button_style, 0);
    lv_style_set_text_color(&model.button_style, lv_color_black());
    lv_style_set_pad_all(&model.button_style, 2);

    lv_style_init(&model.button_style_pressed);
    lv_style_set_bg_color(&model.button_style_pressed, lv_color_black());
    lv_style_set_bg_opa(&model.button_style_pressed, LV_OPA_COVER);
    lv_style_set_text_color(&model.button_style_pressed, lv_color_white());
    lv_style_set_border_color(&model.button_style_pressed, lv_color_black());
    lv_style_set_border_width(&model.button_style_pressed, 1);
    lv_style_set_radius(&model.button_style_pressed, 4);
    lv_style_set_shadow_width(&model.button_style_pressed, 0);
    lv_style_set_outline_width(&model.button_style_pressed, 0);

    model.ui.panel = lv_obj_create(scr);
    lv_obj_remove_flag(
        model.ui.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(model.ui.panel, 280, 190);
    lv_obj_center(model.ui.panel);
    lv_obj_set_style_bg_color(model.ui.panel, lv_color_white(), 0);
    lv_obj_set_style_border_color(model.ui.panel, lv_color_black(), 0);
    lv_obj_set_style_border_width(model.ui.panel, 2, 0);
    lv_obj_set_style_pad_all(model.ui.panel, 8, 0);
    lv_obj_set_flex_flow(model.ui.panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(model.ui.panel, 6, 0);

    model.ui.title = lv_label_create(model.ui.panel);
    lv_label_set_text(model.ui.title, tr("Set Date/Time"));
    lv_obj_set_style_text_font(model.ui.title, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_letter_space(model.ui.title, 1, 0);
    lv_obj_set_style_text_align(model.ui.title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(model.ui.title, lv_pct(100));

    model.ui.time_row = lv_obj_create(model.ui.panel);
    lv_obj_remove_flag(
        model.ui.time_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(model.ui.time_row);
    lv_obj_set_size(model.ui.time_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(model.ui.time_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(model.ui.time_row, 8, 0);
    lv_obj_set_style_pad_row(model.ui.time_row, 0, 0);
    lv_obj_set_style_pad_all(model.ui.time_row, 0, 0);
    lv_obj_set_style_align(model.ui.time_row, LV_ALIGN_CENTER, 0);

    model.ui.hour = create_spinbox_column(*this, model.ui.time_row, 0, 23, 2, 0);
    model.spinboxes[model.spinbox_count++] = model.ui.hour;
    model.spinbox_digits[model.spinbox_count - 1] = 2;
    model.spinbox_min[model.spinbox_count - 1] = 0;
    model.spinbox_max[model.spinbox_count - 1] = 23;
    lv_obj_t *time_sep1 = lv_label_create(model.ui.time_row);
    lv_label_set_text(time_sep1, ":");
    lv_obj_set_style_text_font(time_sep1, &lv_font_chicago_8, 0);

    model.ui.minute = create_spinbox_column(*this, model.ui.time_row, 0, 59, 2, 0);
    model.spinboxes[model.spinbox_count++] = model.ui.minute;
    model.spinbox_digits[model.spinbox_count - 1] = 2;
    model.spinbox_min[model.spinbox_count - 1] = 0;
    model.spinbox_max[model.spinbox_count - 1] = 59;
    lv_obj_t *time_sep2 = lv_label_create(model.ui.time_row);
    lv_label_set_text(time_sep2, ":");
    lv_obj_set_style_text_font(time_sep2, &lv_font_chicago_8, 0);

    model.ui.second = create_spinbox_column(*this, model.ui.time_row, 0, 59, 2, 0);
    model.spinboxes[model.spinbox_count++] = model.ui.second;
    model.spinbox_digits[model.spinbox_count - 1] = 2;
    model.spinbox_min[model.spinbox_count - 1] = 0;
    model.spinbox_max[model.spinbox_count - 1] = 59;

    model.ui.date_row = lv_obj_create(model.ui.panel);
    lv_obj_remove_flag(
        model.ui.date_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(model.ui.date_row);
    lv_obj_set_size(model.ui.date_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(model.ui.date_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(model.ui.date_row, 8, 0);
    lv_obj_set_style_pad_row(model.ui.date_row, 0, 0);
    lv_obj_set_style_pad_all(model.ui.date_row, 0, 0);
    lv_obj_set_style_align(model.ui.date_row, LV_ALIGN_CENTER, 0);

    model.ui.day = create_spinbox_column(*this, model.ui.date_row, 1, 31, 2, 1);
    model.spinboxes[model.spinbox_count++] = model.ui.day;
    model.spinbox_digits[model.spinbox_count - 1] = 2;
    model.spinbox_min[model.spinbox_count - 1] = 1;
    model.spinbox_max[model.spinbox_count - 1] = 31;
    model.ui.date_sep1 = lv_label_create(model.ui.date_row);
    lv_label_set_text(model.ui.date_sep1, "/");
    lv_obj_set_style_text_font(
        model.ui.date_sep1, &lv_font_chicago_8, 0);

    model.ui.month = create_spinbox_column(*this, model.ui.date_row, 1, 12, 2, 1);
    model.spinboxes[model.spinbox_count++] = model.ui.month;
    model.spinbox_digits[model.spinbox_count - 1] = 2;
    model.spinbox_min[model.spinbox_count - 1] = 1;
    model.spinbox_max[model.spinbox_count - 1] = 12;
    model.ui.date_sep2 = lv_label_create(model.ui.date_row);
    lv_label_set_text(model.ui.date_sep2, "/");
    lv_obj_set_style_text_font(
        model.ui.date_sep2, &lv_font_chicago_8, 0);

    model.ui.year = create_spinbox_column(*this, model.ui.date_row, 2000, 2099, 4, 2026);
    model.spinboxes[model.spinbox_count++] = model.ui.year;
    model.spinbox_digits[model.spinbox_count - 1] = 4;
    model.spinbox_min[model.spinbox_count - 1] = 2000;
    model.spinbox_max[model.spinbox_count - 1] = 2099;
    update_date_order(*this);

    lv_obj_t *step_row = lv_obj_create(model.ui.panel);
    lv_obj_remove_flag(step_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(step_row);
    lv_obj_set_size(step_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(step_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(step_row, 12, 0);
    lv_obj_set_style_align(step_row, LV_ALIGN_CENTER, 0);
    lv_obj_set_flex_align(step_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    model.ui.minus_btn = lv_btn_create(step_row);
    lv_obj_set_size(model.ui.minus_btn, 120, 32);
    lv_obj_add_style(model.ui.minus_btn, &model.button_style, 0);
    lv_obj_add_style(model.ui.minus_btn, &model.button_style_pressed, LV_STATE_PRESSED);
    lv_obj_t *minus_lbl = lv_label_create(model.ui.minus_btn);
    lv_label_set_text(minus_lbl, "-");
    lv_obj_center(minus_lbl);
    lv_obj_set_style_text_font(minus_lbl, &lv_font_chicago_32, 0);
    lv_obj_add_event_cb(model.ui.minus_btn, minus_event, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(model.ui.minus_btn, minus_event, LV_EVENT_LONG_PRESSED_REPEAT, this);

    model.ui.plus_btn = lv_btn_create(step_row);
    lv_obj_set_size(model.ui.plus_btn, 120, 32);
    lv_obj_add_style(model.ui.plus_btn, &model.button_style, 0);
    lv_obj_add_style(model.ui.plus_btn, &model.button_style_pressed, LV_STATE_PRESSED);
    lv_obj_t *plus_lbl = lv_label_create(model.ui.plus_btn);
    lv_label_set_text(plus_lbl, "+");
    lv_obj_center(plus_lbl);
    lv_obj_set_style_text_font(plus_lbl, &lv_font_chicago_32, 0);
    lv_obj_add_event_cb(model.ui.plus_btn, plus_event, LV_EVENT_CLICKED, this);
    lv_obj_add_event_cb(model.ui.plus_btn, plus_event, LV_EVENT_LONG_PRESSED_REPEAT, this);

    lv_obj_t *btn_row = lv_obj_create(model.ui.panel);
    lv_obj_remove_flag(btn_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_style_all(btn_row);
    lv_obj_set_size(btn_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(btn_row, 12, 0);
    lv_obj_set_style_align(btn_row, LV_ALIGN_CENTER, 0);
    lv_obj_set_flex_align(btn_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    model.ui.save_btn = lv_btn_create(btn_row);
    lv_obj_set_size(model.ui.save_btn, 120, 32);
    lv_obj_add_style(model.ui.save_btn, &model.button_style, 0);
    lv_obj_add_style(model.ui.save_btn, &model.button_style_pressed, LV_STATE_PRESSED);
    lv_obj_t *save_lbl = lv_label_create(model.ui.save_btn);
    model.ui.save_label = save_lbl;
    lv_label_set_text(save_lbl, tr("Save"));
    lv_obj_center(save_lbl);
    lv_obj_set_style_text_font(save_lbl, &lv_font_chicago_8, 0);
    lv_obj_add_event_cb(model.ui.save_btn, datetime_save_event, LV_EVENT_CLICKED, this);

    model.ui.cancel_btn = lv_btn_create(btn_row);
    lv_obj_set_size(model.ui.cancel_btn, 120, 32);
    lv_obj_add_style(model.ui.cancel_btn, &model.button_style, 0);
    lv_obj_add_style(model.ui.cancel_btn, &model.button_style_pressed, LV_STATE_PRESSED);
    lv_obj_t *cancel_lbl = lv_label_create(model.ui.cancel_btn);
    model.ui.cancel_label = cancel_lbl;
    lv_label_set_text(cancel_lbl, tr("Cancel"));
    lv_obj_center(cancel_lbl);
    lv_obj_set_style_text_font(cancel_lbl, &lv_font_chicago_8, 0);
    lv_obj_add_event_cb(model.ui.cancel_btn, datetime_cancel_event, LV_EVENT_CLICKED, this);

    lv_obj_add_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

void DateTimeEditor::hide()
{
    auto &model = state();
    if (model.ui.panel)
        lv_obj_add_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

void DateTimeEditor::show()
{
    auto &model = state();
    if (model.ui.panel)
        lv_obj_clear_flag(model.ui.panel, LV_OBJ_FLAG_HIDDEN);
}

void DateTimeEditor::enter(const DateTime &current)
{
    auto &model = state();
    if (!model.ui.panel)
        return;

    lv_spinbox_set_value(model.ui.hour, current.hour());
    lv_spinbox_set_value(model.ui.minute, current.minute());
    lv_spinbox_set_value(model.ui.second, current.second());
    lv_spinbox_set_value(model.ui.day, current.day());
    lv_spinbox_set_value(model.ui.month, current.month());
    lv_spinbox_set_value(model.ui.year, current.year());
    model.ui.active_spinbox = model.ui.hour;
    for (int i = 0; i < model.spinbox_count; ++i)
        lv_obj_clear_state(model.spinboxes[i], LV_STATE_CHECKED);
    lv_obj_add_state(model.ui.active_spinbox, LV_STATE_CHECKED);
    select_last_digit(*this, model.ui.active_spinbox);
}

void DateTimeEditor::setDateFormat(UiDateFormat format)
{
    auto &model = state();
    model.date_format =
        format < UI_DATE_FORMAT_COUNT
            ? format
            : UI_DATE_FORMAT_DMY;
    update_date_order(*this);
}

void DateTimeEditor::refreshLanguage()
{
    auto &model = state();
    if (!model.ui.panel)
        return;
    lv_label_set_text(model.ui.title, tr("Set Date/Time"));
    lv_label_set_text(model.ui.save_label, tr("Save"));
    lv_label_set_text(model.ui.cancel_label, tr("Cancel"));
}
