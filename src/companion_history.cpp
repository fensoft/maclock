#include "ui/view_actions.h"
#include <algorithm>

int Companion::measurement(WeatherHistory::Point point) const
{
    if (showGauge) return point.gauge;
    if (app.settings().temperature_unit == UI_TEMPERATURE_FAHRENHEIT)
        return point.temperature * 9 / 5 + 320;
    return point.temperature;
}

void Companion::showHistory()
{
    if (!chart)
    {
        chart = lv_obj_create(panel);
        lv_obj_remove_style_all(chart);
        lv_obj_remove_flag(chart, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(chart, 252, 81);
        lv_obj_set_pos(chart, 18, 30);
        lv_obj_add_event_cb(chart, drawHistory, LV_EVENT_DRAW_MAIN, this);
    }
    lv_obj_add_flag(value, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(detail, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(chart, LV_OBJ_FLAG_HIDDEN);
    const char *unit = showGauge ? (app.weather().type() == WeatherSensorType::Htu2x ? "%" : "hPa") :
        (app.settings().temperature_unit == UI_TEMPERATURE_FAHRENHEIT ? "F" : "C");
    char text[64];
    if (history.ago(0).valid())
        snprintf(text, sizeof(text), "%s  /  %.1f %s", tr("History"), measurement(history.ago(0))/10.0, unit);
    else snprintf(text, sizeof(text), "%s  /  --", tr("History"));
    lv_label_set_text(title, text);
    lv_obj_invalidate(chart);
}

void Companion::drawHistory(lv_event_t *event)
{
    auto &self = *static_cast<Companion *>(lv_event_get_user_data(event));
    auto *layer = lv_event_get_layer(event);
    lv_area_t box;
    lv_obj_get_coords(self.chart, &box);
    auto line = [&](int x, int y, int endX, int endY, unsigned color, int width) {
        lv_draw_line_dsc_t d;
        lv_draw_line_dsc_init(&d);
        d.p1.x = box.x1+x; d.p1.y = box.y1+y;
        d.p2.x = box.x1+endX; d.p2.y = box.y1+endY;
        d.color = lv_color_hex(color);
        d.width = width;
        lv_draw_line(layer, &d);
    };
    auto label = [&](int x, int y, const char *text) {
        lv_draw_label_dsc_t d;
        lv_draw_label_dsc_init(&d);
        d.font = &lv_font_chicago_8;
        d.color = lv_color_black();
        d.text = text;
        d.text_local = true;
        lv_area_t bounds{box.x1+x, box.y1+y, box.x2, box.y1+y+13};
        lv_draw_label(layer, &d, &bounds);
    };
    const unsigned span = self.shortChart ? 36 : 144;
    int low = 32767, high = -32768;
    for (unsigned i = 0; i < span; ++i)
    {
        auto point = self.history.ago(i);
        if (!point.valid()) continue;
        low = std::min(low, self.measurement(point));
        high = std::max(high, self.measurement(point));
    }
    for (int i = 0; i <= 4; ++i)
    {
        line(44, 5+i*15, 249, 5+i*15, 0xaaaaaa, 1);
        line(44+i*51, 5, 44+i*51, 65, 0xcccccc, 1);
    }
    label(44, 68, self.shortChart ? "-6h" : "-24h");
    label(234, 68, "0h");
    if (low > high) { label(0, 27, "--"); return; }
    if (low == high) { low -= 5; high += 5; }
    char text[20];
    snprintf(text, sizeof(text), "%.1f", high/10.0); label(0, 0, text);
    snprintf(text, sizeof(text), "%.1f", low/10.0); label(0, 54, text);
    int priorX = -1, priorY = 0;
    for (unsigned i = 0; i < span; ++i)
    {
        auto point = self.history.ago(i);
        if (!point.valid()) { priorX = -1; continue; }
        const int x = 248 - int(i*204/(span-1));
        const int y = 65 - 60 * (self.measurement(point)-low) / (high-low);
        if (priorX < 0) line(x-1,y,x+1,y,0,3);
        else line(priorX,priorY,x,y,0,2);
        priorX = x;
        priorY = y;
    }
}
