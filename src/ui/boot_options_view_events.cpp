#include "view_actions.h"

void boot_mode_toggle_event(lv_event_t *event)
{
    (void)event;
    g_boot_floppy_emulator = !g_boot_floppy_emulator;
    settings_store.saveBootMode(g_boot_floppy_emulator);
    update_boot_mode_button();
}

void boot_start_clock_event(lv_event_t *event)
{
    (void)event;
    request_state(UI_STATE_EMPTY_SCREEN);
}

void boot_start_emulator_event(lv_event_t *event)
{
    (void)event;
    request_state(UI_STATE_EMULATOR);
}

void boot_diagnostics_event(lv_event_t *event)
{
    (void)event;
    boot_options_view.page_on_show = BOOT_OPTIONS_TOOLS;
    request_state(UI_STATE_DIAGNOSTICS);
}

void boot_wifi_setup_event(lv_event_t *event)
{
    (void)event;
    boot_options_view.page_on_show = BOOT_OPTIONS_WIFI;
    request_state(UI_STATE_WIFI_SETUP);
}

void boot_update_primary_event(lv_event_t *event)
{
    (void)event;
    const UpdateSnapshot update = update_service.snapshot();
    if (update.busy)
        return;

    if (update.stage == UpdateStage::ReadyToReboot)
        active_app->rebootAfterControlUpdate();
    else if (update.update_available)
        active_app->requestControlUpdateInstall();
    else
        active_app->requestControlUpdateCheck();
    boot_options_view.refreshUpdate();
}

void boot_update_refresh_assets_event(lv_event_t *event)
{
    (void)event;
    const UpdateSnapshot update = update_service.snapshot();
    if (update.busy || update.reboot_required)
        return;
    active_app->requestAssetRefresh();
    boot_options_view.refreshUpdate();
}

void boot_update_later_event(lv_event_t *event)
{
    (void)event;
    boot_options_view.standalone_update_prompt = false;
    update_service.dismiss(false);
    request_state(UI_STATE_NORMAL);
}

void boot_update_ignore_event(lv_event_t *event)
{
    (void)event;
    boot_options_view.standalone_update_prompt = false;
    update_service.dismiss(true);
    request_state(UI_STATE_NORMAL);
}

void wifi_setup_back_event(lv_event_t *event)
{
    (void)event;
    request_state(UI_STATE_BOOT_OPTIONS);
}

void boot_exit_event(lv_event_t *event)
{
    (void)event;
    if (boot_options_view.page == BOOT_OPTIONS_HOME)
        request_state(UI_STATE_NORMAL);
    else
        boot_options_view.setPage(BOOT_OPTIONS_HOME);
}

void diagnostics_back_event(lv_event_t *event)
{
    (void)event;
    request_state(UI_STATE_BOOT_OPTIONS);
}
