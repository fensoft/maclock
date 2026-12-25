#include "view_actions.h"

void boot_mode_toggle_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.settings.boot_floppy_emulator = !ctx.settings.boot_floppy_emulator;
    ctx.app.settingsStore().saveBootMode(ctx.settings.boot_floppy_emulator);
    update_boot_mode_button(ctx);
}

void boot_start_clock_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    request_state(ctx, UI_STATE_EMPTY_SCREEN);
}

void boot_start_emulator_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    request_state(ctx, UI_STATE_EMULATOR);
}

void boot_diagnostics_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.boot.page_on_show = BOOT_OPTIONS_TOOLS;
    request_state(ctx, UI_STATE_DIAGNOSTICS);
}

void boot_wifi_setup_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.boot.page_on_show = BOOT_OPTIONS_WIFI;
    request_state(ctx, UI_STATE_WIFI_SETUP);
}

void boot_update_primary_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    const UpdateSnapshot update = ctx.app.updates().snapshot();
    if (update.busy)
        return;

    if (update.stage == UpdateStage::ReadyToReboot)
        ctx.app.rebootAfterControlUpdate();
    else if (update.update_available)
        ctx.app.requestControlUpdateInstall();
    else
        ctx.app.requestControlUpdateCheck();
    ctx.boot.refreshUpdate();
}

void boot_update_refresh_assets_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    const UpdateSnapshot update = ctx.app.updates().snapshot();
    if (update.busy || update.reboot_required)
        return;
    ctx.app.requestAssetRefresh();
    ctx.boot.refreshUpdate();
}

void boot_update_later_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.boot.standalone_update_prompt = false;
    ctx.app.updates().dismiss(false);
    request_state(ctx, UI_STATE_NORMAL);
}

void boot_update_ignore_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    ctx.boot.standalone_update_prompt = false;
    ctx.app.updates().dismiss(true);
    request_state(ctx, UI_STATE_NORMAL);
}

void wifi_setup_back_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    request_state(ctx, UI_STATE_BOOT_OPTIONS);
}

void boot_exit_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    if (ctx.boot.page == BOOT_OPTIONS_HOME)
        request_state(ctx, UI_STATE_NORMAL);
    else
        ctx.boot.setPage(BOOT_OPTIONS_HOME);
}

void diagnostics_back_event(lv_event_t *event)
{
    auto &ctx = event_context(event);
    request_state(ctx, UI_STATE_BOOT_OPTIONS);
}
