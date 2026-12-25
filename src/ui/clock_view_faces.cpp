#include "view_actions.h"

void ClockView::init(lv_obj_t *screen)
{
    ui().clock.initScreensavers(screen);
}

void ClockView::show(const ClockRenderSnapshot &snapshot)
{
    ui().shell.hideAll();
    ui().clock.screensaver_active = false;
    if (ui().clock.custom_face)
        lv_obj_add_flag(ui().clock.custom_face, LV_OBJ_FLAG_HIDDEN);
    ui().clock.showCustomFace(snapshot);
}

void ClockView::update(const ClockRenderSnapshot &snapshot)
{
    ui().clock.updateCustomFace(snapshot);
}
