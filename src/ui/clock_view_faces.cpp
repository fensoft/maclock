#include "view_actions.h"

void ClockView::init(lv_obj_t *screen)
{
    ctx.clock.initScreensavers(screen);
}

void ClockView::show(const ClockRenderSnapshot &snapshot)
{
    ctx.shell.hideAll();
    ctx.clock.screensaver_active = false;
    if (ctx.clock.custom_face)
        lv_obj_add_flag(ctx.clock.custom_face, LV_OBJ_FLAG_HIDDEN);
    ctx.clock.showCustomFace(snapshot);
}

void ClockView::update(const ClockRenderSnapshot &snapshot)
{
    ctx.clock.updateCustomFace(snapshot);
}
