#include "ui/view_actions.h"
#include "companion_navigation.h"
#include <algorithm>

namespace
{
lv_obj_t *surface(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t color)
{
    auto *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_bg_color(obj, color, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

lv_obj_t *label(lv_obj_t *parent, int x, int y, int width, int height,
                const lv_font_t *font = &lv_font_chicago_8)
{
    auto *obj = lv_label_create(parent);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_black(), 0);
    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
    return obj;
}

unsigned buttonIndex(lv_event_t *event)
{
    auto *target = static_cast<lv_obj_t *>(lv_event_get_current_target(event));
    return reinterpret_cast<uintptr_t>(lv_obj_get_user_data(target));
}
}

void Companion::buildScreen(UiContext &ctx)
{
    const auto black = lv_color_black(), white = lv_color_white();
    desktop = surface(lv_screen_active(), 0, 0, 304, 224, white);
    lv_obj_add_flag(desktop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(desktop, [](lv_event_t *e) {
        auto &owner = event_context(e).app;
        if (owner.plusVisible() && lv_event_get_target(e) == lv_event_get_current_target(e))
            owner.plus().press(4);
    }, LV_EVENT_CLICKED, &ctx);
    auto *background = lv_image_create(desktop);
    set_image_src(background, ctx.shell.background_buf, "S:/background.png");
    surface(desktop, 0, 0, 304, 20, white);
    auto *menu = lv_image_create(desktop);
    lv_image_set_src(menu, "S:/clockface/macintosh/menu.png");
    menuTitles = label(desktop, 41, 3, 224, 16);
    lv_obj_set_style_text_align(menuTitles, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_long_mode(menuTitles, LV_LABEL_LONG_CLIP);
    auto *corners = lv_image_create(desktop);
    set_image_src(corners, ctx.shell.corners_buf, "S:/corners.png");

    // Match the Macintosh window frame used by Configuration. The panel
    // catches taps on unused space so only clicks outside it hit the desktop.
    panel = surface(desktop, 6, 26, 292, 192, white);
    lv_obj_add_flag(panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_border_width(panel, 2, 0);
    lv_obj_set_style_border_color(panel, black, 0);
    for (int y = 4; y <= 14; y += 2)
        surface(panel, 1, y, 286, 1, black);
    surface(panel, 0, 19, 288, 1, black);
    surface(panel, 12, 4, 13, 11, white);
    surface(panel, 263, 4, 13, 11, white);
    surface(panel, 264, 4, 11, 11, black);
    surface(panel, 265, 5, 9, 9, white);
    surface(panel, 264, 4, 7, 7, black);
    surface(panel, 265, 5, 5, 5, white);
    title = label(panel, 0, 0, LV_SIZE_CONTENT, 16);
    lv_obj_set_style_max_width(title, 228, 0);
    lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
    lv_obj_set_style_pad_hor(title, 5, 0);
    lv_obj_set_style_pad_top(title, 1, 0);
    lv_obj_set_style_bg_opa(title, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(title, white, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 1);
    // Only the content can change palette. The title, frame and navigation
    // never inherit the terminal or display-test colors.
    content = surface(panel, 5, 25, 278, 89, white);
    value = label(content, 0, 6, 278, 40, &lv_font_chicago_32);
    detail = label(content, 0, 48, 278, 40);
    surface(panel, 0, 153, 288, 1, black);
    counter = label(panel, 101, 165, 86, 20);
    for (uintptr_t i = 0; i < 6; ++i)
    {
        auto *button = create_action_button(ctx, panel, "", [](lv_event_t *e) {
            auto &owner = event_context(e).app;
            if (owner.plusVisible()) owner.plus().press(buttonIndex(e));
        });
        buttons[i] = button;
        lv_obj_set_user_data(button, reinterpret_cast<void *>(i));
        lv_obj_set_style_pad_all(button, 0, 0);
        if (i == 4)
        {
            lv_obj_set_size(button, 11, 11);
            lv_obj_set_pos(button, 13, 4);
            lv_obj_set_ext_click_area(button, 8);
        }
        else
        {
            lv_obj_set_size(button, 90, 30);
            lv_obj_set_pos(button, 5 + (i % 3) * 94, i < 3 ? 119 : 157);
        }
    }
}

void Companion::switchPage(Page next)
{
    if (page != next)
    {
        app.display().cancelHeldTouch();
        if (page == Jukebox) stopPlaylist();
        if (page == Arcade) arcade.mode = PocketArcade::Menu;
        testPage = 0;
        page = next;
    }
    redraw = true;
}

void Companion::navigate(int direction)
{
    Page pages[Pages];
    const unsigned count = sequence(pages, allApps);
    if (!count) { app.requestState(UiState::Normal); return; }
    unsigned index = 0;
    while (index < count && pages[index] != page) ++index;
    if (index == count) index = 0;
    else if (direction > 0) index = (index + 1) % count;
    else if (direction < 0) index = (index + count - 1) % count;
    if (pages[index] != page) switchPage(pages[index]);
    if (counter) lv_label_set_text_fmt(counter, "%u / %u", index + 1, count);
}

void Companion::turn(int delta)
{
    if (delta && page != Checkup) navigate(delta);
}

void Companion::openSequence(bool all, bool last)
{
    allApps = all;
    Page pages[Pages];
    const unsigned count = sequence(pages, all);
    if (!count) return;
    switchPage(pages[last ? count - 1 : 0]);
    dismissShortcuts();
    app.requestState(UiState::Plus);
}

void Companion::openAction(const char *action)
{
    if (!strcmp(action, "alarms"))
        app.requestState(UiState::AlarmEditor);
    else
    {
        int index = companion_navigation::indexOf(action);
        if (index < 0 || !available(action)) return;
        allApps = true;
        switchPage(pageAt(index));
        app.requestState(UiState::Plus);
    }
    dismissShortcuts();
}

void Companion::dismissShortcuts()
{
    if (overlay && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN))
    {
        app.display().cancelHeldTouch();
        lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

void Companion::updateShortcuts(uint32_t now)
{
    if (overlay && now - overlayStarted >= (navigation["overlay"] | 3U) * 1000U)
        dismissShortcuts();
}

void Companion::clockTap(UiContext &ctx, int x, int y, uint32_t now)
{
    // Keep a way out even if one custom action covers the entire dial.
    if (overlay && !lv_obj_has_flag(overlay, LV_OBJ_FLAG_HIDDEN) && y >= 180)
        return; // LVGL dispatches this tap to the visible shortcut.
    const char *action = y >= 180 && x >= 264 ? nullptr : ctx.clock.tapActionAt(x, y);
    if (action && (!strcmp(action, "alarms") || available(action)))
    {
        openAction(action);
        return;
    }
    if (!overlay)
    {
        overlay = surface(lv_screen_active(), 0, 180, 304, 44, lv_color_white());
        for (uintptr_t i = 0; i < 3; ++i)
        {
            auto *button = create_action_button(ctx, overlay, "", [](lv_event_t *e) {
                auto &self = event_context(e).app.plus();
                if (lv_obj_has_flag(self.overlay, LV_OBJ_FLAG_HIDDEN)) return;
                unsigned i = buttonIndex(e);
                self.openSequence(i == 1, i == 0);
            });
            lv_obj_set_user_data(button, reinterpret_cast<void *>(i));
            lv_obj_set_size(button, 96, 36);
            lv_obj_set_pos(button, 4 + 100*i, 4);
        }
    }
    const char *labels[] = {tr("< Prev"), tr("All"), tr("Next >")};
    for (int i = 0; i < 3; ++i)
        lv_label_set_text(lv_obj_get_child(lv_obj_get_child(overlay, i), 0), labels[i]);
    overlayStarted = now;
    lv_obj_move_foreground(overlay);
    lv_obj_clear_flag(overlay, LV_OBJ_FLAG_HIDDEN);
}

void Companion::showTimers(uint32_t now)
{
    auto &timer = app.timer();
    const auto i = timerIndex;
    lv_label_set_text_fmt(title, "%s %u / %u   %s", tr("Timer"), unsigned(i+1),
                          unsigned(kTimerCount), timer.label(i));
    const auto seconds = timer.active(i) ? timer.remainingSeconds(now, i) : timer.selectedMinutes(i) * 60U;
    lv_label_set_text_fmt(value, "%02u:%02u", unsigned(seconds/60), unsigned(seconds%60));
    char row[80] = {};
    for (unsigned n = 0; n < kTimerCount; ++n)
    {
        const auto left = timer.active(n) ? timer.remainingSeconds(now,n) : timer.selectedMinutes(n)*60U;
        size_t used = strlen(row);
        snprintf(row + used, sizeof(row)-used, "%s%u: %02u:%02u   ", timer.paused(n) ? "||" :
                 timer.active(n) ? ">" : "", n+1, unsigned(left/60), unsigned(left%60));
    }
    lv_label_set_text(detail, row);
    const char *labels[] = {tr("Next timer"), !timer.active(i) ? tr("Start") :
                            timer.paused(i) ? tr("Resume") : tr("Pause"), tr("Reset")};
    for (int n = 0; n < 3; ++n)
    {
        lv_obj_clear_flag(buttons[n], LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(lv_obj_get_child(buttons[n], 0), labels[n]);
    }
}
