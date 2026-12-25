#include "view_actions.h"

void boot_mode_toggle_event(lv_event_t *event)
{
    (void)event;
    ui().settings.boot_floppy_emulator = !ui().settings.boot_floppy_emulator;
    ui().app.settingsStore().saveBootMode(ui().settings.boot_floppy_emulator);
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
    ui().boot.page_on_show = BOOT_OPTIONS_TOOLS;
    request_state(UI_STATE_DIAGNOSTICS);
}

void boot_wifi_setup_event(lv_event_t *event)
{
    (void)event;
    ui().boot.page_on_show = BOOT_OPTIONS_WIFI;
    request_state(UI_STATE_WIFI_SETUP);
}

void boot_update_primary_event(lv_event_t *event)
{
    (void)event;
    const UpdateSnapshot update = ui().app.updates().snapshot();
    if (update.busy)
        return;

    if (update.stage == UpdateStage::ReadyToReboot)
        ui().app.rebootAfterControlUpdate();
    else if (update.update_available)
        ui().app.requestControlUpdateInstall();
    else
        ui().app.requestControlUpdateCheck();
    ui().boot.refreshUpdate();
}

void boot_update_refresh_assets_event(lv_event_t *event)
{
    (void)event;
    const UpdateSnapshot update = ui().app.updates().snapshot();
    if (update.busy || update.reboot_required)
        return;
    ui().app.requestAssetRefresh();
    ui().boot.refreshUpdate();
}

void boot_update_later_event(lv_event_t *event)
{
    (void)event;
    ui().boot.standalone_update_prompt = false;
    ui().app.updates().dismiss(false);
    request_state(UI_STATE_NORMAL);
}

void boot_update_ignore_event(lv_event_t *event)
{
    (void)event;
    ui().boot.standalone_update_prompt = false;
    ui().app.updates().dismiss(true);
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
    if (ui().boot.page == BOOT_OPTIONS_HOME)
        request_state(UI_STATE_NORMAL);
    else
        ui().boot.setPage(BOOT_OPTIONS_HOME);
}

void diagnostics_back_event(lv_event_t *event)
{
    (void)event;
    request_state(UI_STATE_BOOT_OPTIONS);
}
