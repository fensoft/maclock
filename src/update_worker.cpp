#ifdef MACLOCK_UPDATE_COMBINED_SOURCE
void update_worker(void *context)
{
    auto *state =
        static_cast<UpdateService::State *>(context);
    WorkerAction action = WorkerAction::None;
    portENTER_CRITICAL(&state->mux);
    const auto generation = state->admission.owner;
    action = state->requested_action;
    state->requested_action = WorkerAction::None;
    portEXIT_CRITICAL(&state->mux);

    if (action == WorkerAction::Check)
        perform_check(*state);
    else if (action == WorkerAction::Install)
    {
#ifdef MACLOCK_LOCAL
        set_error(
            *state,
            "Firmware installation is unavailable in the simulator");
#else
        perform_install(*state);
#endif
    }
    else if (action == WorkerAction::RefreshAssets)
    {
#ifdef MACLOCK_LOCAL
        set_error(
            *state,
            "Asset refresh is unavailable in the simulator");
#else
        perform_asset_refresh(*state);
#endif
    }

    portENTER_CRITICAL(&state->mux);
    if (action == WorkerAction::RefreshAssets)
    {
        if (state->snapshot.reboot_required)
            state->asset_refresh_requested = false;
        else
            state->asset_retry.failed(millis());
    }
    state->admission.finish(generation);
    portEXIT_CRITICAL(&state->mux);
    vTaskDelete(nullptr);
}

bool start_worker(
    UpdateService::State &state, WorkerAction action)
{
    static constexpr uint32_t kWorkerStackSize =
        16U * 1024U;

    portENTER_CRITICAL(&state.mux);
    const auto generation = state.admission.reserve(
        !state.recovery_ok || state.pending_verify || state.snapshot.busy || (action == WorkerAction::Install &&
                                !state.snapshot.update_available),
        state.snapshot.reboot_required);
    if (!generation)
    {
        portEXIT_CRITICAL(&state.mux);
        return false;
    }
    state.requested_action = action;
    state.snapshot.busy = true;
    state.snapshot.assets_only = action == WorkerAction::RefreshAssets;
    state.snapshot.prompt_pending = false;
    state.snapshot.progress = 0;
    state.snapshot.changed_assets = 0;
    state.snapshot.project_conflicts = 0;
    state.snapshot.stage = action == WorkerAction::Install
        ? UpdateStage::DownloadingAssets : UpdateStage::Checking;
    copy_text(state.snapshot.message, sizeof(state.snapshot.message), "Starting update operation");
    if (action == WorkerAction::Check)
    {
        state.check_requested = false;
        state.first_check_complete = true;
        state.last_check_ms = millis();
    }
    portEXIT_CRITICAL(&state.mux);
    const BaseType_t created = xTaskCreatePinnedToCore(
        update_worker, "MaclockUpdate", kWorkerStackSize,
        &state, 1, nullptr, 0);

    if (created != pdPASS)
    {
        set_error(
            state,
            "Not enough internal memory to check for updates");
        portENTER_CRITICAL(&state.mux);
        if (action == WorkerAction::RefreshAssets)
            state.asset_retry.failed(millis());
        state.admission.finish(generation);
        portEXIT_CRITICAL(&state.mux);
    }
    return created == pdPASS;
}
} // namespace
#endif
