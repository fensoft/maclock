#include "ui/view_actions.h"

namespace
{
constexpr int cellWidth = 37, cellHeight = 13;
constexpr int headerHeight = 15, daysTop = headerHeight + 2;
constexpr int gridWidth = 7 * cellWidth - 1, gridHeight = daysTop + 6 * cellHeight;
const char *const weekdays[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
}

void Companion::showCalendar()
{
    if (!calendar)
    {
        calendar = lv_obj_create(panel);
        lv_obj_remove_style_all(calendar);
        lv_obj_remove_flag(calendar, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(calendar, gridWidth, gridHeight);
        lv_obj_set_pos(calendar, 16, 21);
        lv_obj_add_event_cb(calendar, calendarEvent, LV_EVENT_DRAW_MAIN, this);
        lv_obj_add_event_cb(calendar, calendarEvent, LV_EVENT_CLICKED, this);
    }
    lv_obj_add_flag(value, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(detail, LV_OBJ_FLAG_HIDDEN);
    const DateTime date = app.rtc().now();
    if (followToday && !app.rtc().valid())
    {
        lv_label_set_text(title, "RTC --");
        lv_obj_add_flag(calendar, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (followToday) month.go(date.year(), date.month());
    currentDay = app.rtc().valid() && month.year() == date.year() && month.month() == date.month()
        ? date.day() : 0;
    if (selectedDay)
        lv_label_set_text_fmt(title, "%04d-%02d-%02d", month.year(), month.month(), selectedDay);
    else lv_label_set_text_fmt(title, "%s  %02d / %04d", tr("Month"), month.month(), month.year());
    lv_obj_clear_flag(calendar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(calendar);
}

void Companion::calendarEvent(lv_event_t *event)
{
    auto &self = *static_cast<Companion *>(lv_event_get_user_data(event));
    lv_area_t box;
    lv_obj_get_coords(self.calendar, &box);
    if (lv_event_get_code(event) == LV_EVENT_CLICKED)
    {
        auto *input = lv_indev_active();
        if (!input) return;
        lv_point_t point;
        lv_indev_get_point(input, &point);
        if (point.x < box.x1 || point.x > box.x2 || point.y < box.y1 + daysTop || point.y > box.y2)
            return;
        const int row = (point.y - box.y1 - daysTop) / cellHeight;
        const auto day = self.month.dayAt(row * 7 + (point.x - box.x1) / cellWidth);
        if (day)
        {
            self.selectedDay = day;
            self.followToday = false;
            self.redraw = true;
        }
        return;
    }
    auto *layer = lv_event_get_layer(event);
    uint32_t events = 0;
    const auto &agenda = self.network.calendar().items;
    for (unsigned i = 0; i < agenda.count; ++i)
    {
        const DateTime day(agenda.rows[i].start);
        if (day.year() == self.month.year() && day.month() == self.month.month() &&
            day.day() > 0 && day.day() <= 31)
            events |= 1UL << day.day();
    }
    for (int i = 0; i < 49; ++i)
    {
        const int day = self.month.dayAt(i-7);
        if (i >= 7 && !day) continue;
        const int x = box.x1 + (i % 7) * cellWidth;
        const int y = box.y1 + (i < 7 ? 0 : daysTop + (i / 7 - 1) * cellHeight);
        const int height = i < 7 ? headerHeight : cellHeight;
        lv_area_t cell{x, y, x + cellWidth-2, y + height-1};
        const bool current = i < 7 || day == self.currentDay;
        if (current || day == self.selectedDay)
        {
            lv_draw_rect_dsc_t bg;
            lv_draw_rect_dsc_init(&bg);
            bg.bg_color = current ? lv_color_black() : lv_color_hex(0xbbbbbb);
            lv_draw_rect(layer, &bg, &cell);
        }
        char number[5];
        snprintf(number, sizeof(number), "%d%s", day, (events & (1UL << day)) ? "." : "");
        lv_draw_label_dsc_t label;
        lv_draw_label_dsc_init(&label);
        label.text = i < 7 ? tr(weekdays[i]) : number;
        label.text_local = true;
        label.align = LV_TEXT_ALIGN_CENTER;
        label.font = &lv_font_chicago_8;
        label.ofs_y = (height - lv_font_get_line_height(label.font)) / 2;
        label.color = current ? lv_color_white() : lv_color_black();
        lv_draw_label(layer, &label, &cell);
    }
}
