#include "ui/view_actions.h"
#include <algorithm>

namespace
{
// Monochrome 12 x 12 pictograms. Order matches Companion::Page.
constexpr uint16_t pictures[][12] = {
    {0xffe,0x802,0xbee,0xa2f,0xbeb,0x80b,0xbeb,0x80b,0xbeb,0x803,0x402,0x3fc},
    {0x110,0x7fe,0x511,0x7ff,0x401,0x555,0x401,0x555,0x401,0x555,0x401,0x7ff},
    {0x060,0x0f0,0x198,0x30c,0x606,0xc03,0xbfd,0x204,0x264,0x264,0x264,0x3fc},
    {0x000,0xfff,0xc03,0xa05,0x909,0x891,0x861,0x891,0x909,0xa05,0xfff,0x000},
    {0x090,0x168,0x060,0x3fc,0x402,0x801,0x861,0x861,0x801,0x402,0x204,0x1f8},
    {0x1f8,0x264,0x492,0x492,0x909,0xfff,0x909,0x909,0x492,0x492,0x264,0x1f8},
    {0xfff,0x402,0x5fa,0x2f4,0x168,0x090,0x090,0x124,0x264,0x4f2,0x5fa,0xfff},
    {0x000,0x1f8,0x204,0x7fe,0x801,0xa09,0xf15,0xa09,0x861,0x999,0x606,0x000},
    {0x402,0x606,0x50a,0x4f2,0x801,0x999,0x999,0x861,0x801,0x492,0x402,0x3fc},
    {0xfff,0x801,0xfff,0x801,0xa01,0x901,0x881,0x901,0xa79,0x801,0x801,0xfff},
    {0x060,0x090,0x108,0x264,0x264,0x462,0x462,0x801,0x861,0x861,0x801,0xfff},
    {0x00f,0x0ff,0x0c1,0x081,0x081,0x081,0x08f,0x79f,0xf9e,0xf80,0x700,0x000},
    {0x3fc,0x402,0x999,0x999,0x801,0x8f1,0x861,0x402,0x3fc,0x060,0x060,0x1f8},
    {0x208,0xfff,0xa09,0xfff,0x801,0x971,0xb11,0x911,0x921,0x921,0x801,0xfff},
    {0x800,0x802,0x805,0x908,0xa88,0xc50,0x820,0x800,0xfff,0x000,0x444,0x000},
    {0x060,0x462,0x264,0x0f0,0x108,0x909,0x13c,0x242,0x40e,0x801,0x801,0x7fe}
};

void visible(lv_obj_t *object, bool show)
{
    if (show) lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
}

void fill(lv_layer_t *layer, lv_color_t color, int x, int y, int w, int h)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = color;
    lv_area_t bounds{x, y, x + w - 1, y + h - 1};
    lv_draw_rect(layer, &d, &bounds);
}
}

const char *Companion::pageName(Page id) const
{
    static const char *const names[] = {
        "RSS", "Agenda", "Home", "Inbox", "Pomodoro", "World", "Countdown",
        "Arcade", "Pixel", "Terminal", "Parody", "Jukebox", "Diagnostics", "Month", "History", "Forecast"
    };
    static_assert(sizeof(names) / sizeof(*names) == Pages && Pages <= 32);
    return tr(names[id]);
}

unsigned Companion::iconAt(unsigned slot) const
{
    unsigned position = sheet * iconCount + slot;
    for (unsigned id = 0; id < Pages; ++id)
        if (bool(removed & (1UL << id)) == browsingTrash && position-- == 0) return id;
    return Pages;
}

unsigned Companion::sheets() const
{
    unsigned count = 0;
    for (unsigned id = 0; id < Pages; ++id)
        if (bool(removed & (1UL << id)) == browsingTrash) ++count;
    return count ? (count + iconCount - 1) / iconCount : 1;
}

void Companion::drawPaper(lv_event_t *event)
{
    const auto &self = *static_cast<Companion *>(lv_event_get_user_data(event));
    auto *layer = lv_event_get_layer(event);
    const auto gray = lv_color_hex(0x989898);
    if (self.paper == 0 || self.paper == 2)
        for (int y = 25; y < 224; y += self.paper ? 12 : 4)
            fill(layer, gray, 0, y, 304, 1);
    if (self.paper == 1 || self.paper == 2)
        for (int x = 0; x < 304; x += self.paper == 1 ? 5 : 12)
            fill(layer, gray, x, 24, 1, 200);
}

void Companion::drawIcon(lv_event_t *event)
{
    auto &self = *static_cast<Companion *>(lv_event_get_user_data(event));
    auto *button = static_cast<lv_obj_t *>(lv_event_get_current_target(event));
    const auto id = self.iconAt(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(button)));
    static_assert(sizeof(pictures) / sizeof(*pictures) == Pages);
    if (id >= Pages) return;
    lv_area_t bounds;
    lv_obj_get_coords(button, &bounds);
    auto *layer = lv_event_get_layer(event);
    const int x = bounds.x1 + 16, y = bounds.y1 + 4;
    fill(layer, lv_color_white(), x-1, y-1, 38, 38);
    for (int row = 0; row < 12; ++row)
    {
        const unsigned bits = pictures[id][row];
        for (int i = 0; i < 12;)
        {
            if (!(bits & (0x800 >> i))) { ++i; continue; }
            const int start = i;
            while (i < 12 && (bits & (0x800 >> i))) ++i;
            fill(layer, lv_color_black(), x + start*3, y + row*3, (i-start)*3, 3);
        }
    }
}

void Companion::buildDesktop()
{
    desktop = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(desktop);
    lv_obj_remove_flag(desktop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(desktop, 304, 224);
    lv_obj_set_style_bg_opa(desktop, LV_OPA_COVER, 0);
    lv_obj_add_event_cb(desktop, drawPaper, LV_EVENT_DRAW_MAIN, this);
    dock = lv_obj_create(desktop);
    lv_obj_remove_style_all(dock);
    lv_obj_remove_flag(dock, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(dock, 304, 224);
    auto make = [&](unsigned id, const char *text, int x, int y, int w, int h) {
        auto *button = lv_button_create(dock);
        keys[id] = button;
        lv_obj_remove_style_all(button);
        lv_obj_set_size(button, w, h);
        lv_obj_set_pos(button, x, y);
        lv_obj_set_user_data(button, reinterpret_cast<void *>(uintptr_t(id)));
        lv_obj_set_style_bg_color(button, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(button, 1, 0);
        lv_obj_set_style_border_color(button, lv_color_black(), 0);
        lv_obj_set_style_bg_color(button, lv_color_black(), LV_STATE_PRESSED);
        lv_obj_set_style_text_color(button, lv_color_black(), 0);
        lv_obj_set_style_text_color(button, lv_color_white(), LV_STATE_PRESSED);
        lv_obj_set_style_text_font(button, &lv_font_chicago_8, 0);
        auto *label = lv_label_create(button);
        lv_label_set_text(label, text);
        lv_obj_center(label);
        lv_obj_add_event_cb(button, desktopEvent, LV_EVENT_CLICKED, this);
    };
    make(Clock, tr("Clock"), 0, 0, 70, 24);
    make(Paper, tr("Pattern"), 69, 0, 77, 24);
    make(Edit, tr("Arrange"), 145, 0, 72, 24);
    make(Settings, tr("Back"), 216, 0, 88, 24);
    for (unsigned i = 0; i < iconCount; ++i)
    {
        make(i, "", 4 + 76*(i%4), 35 + 74*(i/4), 68, 61);
        auto *button = keys[i];
        lv_obj_set_style_bg_opa(button, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(button, 0, 0);
        lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_STATE_PRESSED);
        auto *label = lv_obj_get_child(button, 0);
        lv_obj_set_style_bg_color(label, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(label, lv_color_black(), 0);
        lv_obj_set_style_pad_hor(label, 2, 0);
        lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -1);
        lv_obj_add_flag(button, LV_OBJ_FLAG_PRESS_LOCK);
        for (auto code : {LV_EVENT_PRESSED, LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST})
            lv_obj_add_event_cb(button, desktopEvent, code, this);
        lv_obj_add_event_cb(button, drawIcon, LV_EVENT_DRAW_MAIN, this);
    }
    make(Previous, "<", 6, 188, 42, 30);
    make(Next, ">", 115, 188, 42, 30);
    make(Trash, "", 172, 188, 126, 30);
    counter = lv_label_create(dock);
    lv_obj_set_style_text_font(counter, &lv_font_chicago_8, 0);
    lv_obj_set_style_text_color(counter, lv_color_black(), 0);
    lv_obj_set_style_bg_color(counter, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(counter, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(counter, 3, 0);
    lv_obj_align(counter, LV_ALIGN_BOTTOM_LEFT, 58, -16);
}

void Companion::refreshDesktop()
{
    sheet %= sheets();
    lv_obj_set_style_bg_color(desktop, paper == 3 ? lv_color_hex(0xacc5cf) : lv_color_hex(0xe4e4e4), 0);
    lv_obj_invalidate(desktop);
    auto label = [&](unsigned id, const char *text) { lv_label_set_text(lv_obj_get_child(keys[id], 0), text); };
    label(Clock, tr("Clock"));
    label(Settings, tr("Back"));
    label(Paper, tr("Pattern"));
    label(Edit, removing ? "OK" : tr("Arrange"));
    label(Trash, browsingTrash ? tr("Restore all") : tr("Trash"));
    lv_label_set_text_fmt(counter, "%d/%d", int(sheet+1), int(sheets()));
    for (unsigned i = 0; i < iconCount; ++i)
    {
        const auto id = iconAt(i);
        visible(keys[i], id != Pages);
        lv_obj_set_pos(keys[i], 4 + 76*(i%4), 35 + 74*(i/4));
        if (id == Pages) continue;
        label(i, pageName(static_cast<Page>(id)));
        lv_obj_set_style_border_width(keys[i], removing || browsingTrash ? 1 : 0, 0);
    }
}

void Companion::showWindow(bool visibleWindow)
{
    opened = visibleWindow;
    visible(dock, !opened);
    visible(panel, opened);
    if (!opened) refreshDesktop();
    else lv_obj_set_pos(panel, 16, 32);
    redraw = true;
}

void Companion::desktopCommand(unsigned key)
{
    lv_display_trigger_activity(nullptr);
    if (key == Clock || key == Settings)
    {
        app.requestState(key == Clock ? UiState::Normal : UiState::BootOptions);
        return;
    }
    if (key == Previous || key == Next)
        sheet = (sheet + (key == Next ? 1 : sheets()-1)) % sheets();
    if (key == Paper)
    {
        paper = (paper + 1) % 4;
        if (writable) store.putUChar("deskPaper", paper);
    }
    if (key == Edit)
    {
        if (browsingTrash) { browsingTrash = false; sheet = 0; }
        else removing = !removing;
    }
    if (key == Trash)
    {
        if (browsingTrash)
        {
            removed = 0;
            if (writable) store.putInt("deskTrash", int32_t(removed));
        }
        browsingTrash = !browsingTrash;
        removing = false;
        sheet = 0;
    }
    if (key < iconCount)
    {
        const auto id = iconAt(key);
        if (id == Pages) return;
        if (!removing && !browsingTrash)
        {
            page = static_cast<Page>(id);
            showWindow(true);
            return;
        }
        removed ^= 1UL << id;
        if (writable) store.putInt("deskTrash", int32_t(removed));
        if (browsingTrash && !removed) browsingTrash = false;
        removing = false;
    }
    refreshDesktop();
}

void Companion::desktopEvent(lv_event_t *event)
{
    auto &self = *static_cast<Companion *>(lv_event_get_user_data(event));
    auto *target = static_cast<lv_obj_t *>(lv_event_get_current_target(event));
    const auto code = lv_event_get_code(event);
    auto *input = lv_indev_active();
    if (target == self.title)
    {
        if (!input) return;
        lv_point_t delta;
        lv_indev_get_vect(input, &delta);
        const int x = lv_obj_get_x(self.panel) + delta.x;
        const int y = lv_obj_get_y(self.panel) + delta.y;
        lv_obj_set_pos(self.panel, std::clamp(x, 0, 32), std::clamp(y, 0, 44));
        return;
    }
    const auto key = reinterpret_cast<uintptr_t>(lv_obj_get_user_data(target));
    if (code == LV_EVENT_CLICKED)
    {
        if (!self.dragging || key >= iconCount) self.desktopCommand(key);
        self.dragging = false;
        return;
    }
    if (!input) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED)
    {
        self.dragging = false;
        self.dragStart = point;
    }
    else if (code == LV_EVENT_PRESSING && !self.browsingTrash)
    {
        if (abs(point.x - self.dragStart.x) + abs(point.y - self.dragStart.y) > 8)
            self.dragging = true;
        if (self.dragging)
        {
            lv_obj_move_foreground(target);
            lv_obj_set_pos(target, point.x - 34, point.y - 30);
        }
    }
    else if ((code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) && self.dragging)
    {
        if (code == LV_EVENT_RELEASED && point.y >= 188 && point.x >= 172)
        {
            self.removing = true;
            self.desktopCommand(key);
        }
        else self.refreshDesktop();
    }
}
