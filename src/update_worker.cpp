#include "update_service_internal.h"
#include <freertos/task.h>
#include <strings.h>

namespace
{
static constexpr uint32_t kCheckIntervalMs =
    24UL * 60UL * 60UL * 1000UL;
static constexpr uint32_t kLaterIntervalMs =
    24UL * 60UL * 60UL * 1000UL;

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

    state->run(action);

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
        state, action == WorkerAction::Install && !state.snapshot.update_available);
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
    strlcpy(state.snapshot.message, "Starting update operation", sizeof(state.snapshot.message));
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
        portENTER_CRITICAL(&state.mux);
        state.requested_action = WorkerAction::None;
        state.snapshot.stage = UpdateStage::Error;
        state.snapshot.busy = false;
        strlcpy(state.snapshot.message, "Not enough internal memory to start update",
                sizeof(state.snapshot.message));
        if (action == WorkerAction::RefreshAssets)
            state.asset_retry.failed(millis());
        state.admission.finish(generation);
        portEXIT_CRITICAL(&state.mux);
    }
    return created == pdPASS;
}
} // namespace

void UpdateService::tick(
    const WifiModeSnapshot &wifi,
    bool allow_device_prompt,
    bool allow_network_check)
{
    if (!state_)
        return;
    if (allow_network_check && needsNetworkCheck(wifi))
        start_worker(*state_, WorkerAction::Check);
    const uint32_t now = millis();
    portENTER_CRITICAL(&state_->mux);
    // Expire the snooze even while the screen is busy. An inactive deadline
    // must not become a future deadline when the high bit of millis flips.
    if (state_->prompt_snoozed &&
        now - state_->prompt_snoozed_at_ms >= kLaterIntervalMs)
        state_->prompt_snoozed = false;
    state_->snapshot.prompt_pending =
        allow_device_prompt && state_->admission.available(*state_) &&
        !state_->prompt_snoozed && state_->snapshot.update_available &&
        strcasecmp(state_->snapshot.latest_version, state_->ignored_version) != 0;
    portEXIT_CRITICAL(&state_->mux);
}

bool UpdateService::needsNetworkCheck(
    const WifiModeSnapshot &wifi) const
{
    if (!state_ || !wifi.enabled || !wifi.connected ||
        wifi.portal_active)
    {
        return false;
    }

    const uint32_t now = millis();
    portENTER_CRITICAL(&state_->mux);
    const bool needed =
        state_->admission.available(*state_) &&
        (state_->check_requested ||
         !state_->first_check_complete ||
         now - state_->last_check_ms >= kCheckIntervalMs);
    portEXIT_CRITICAL(&state_->mux);
    return needed;
}

bool UpdateService::needsAssetRefresh(
    const WifiModeSnapshot &wifi) const
{
    if (!state_ || !wifi.enabled || !wifi.connected ||
        wifi.portal_active)
        return false;
    portENTER_CRITICAL(&state_->mux);
    const bool needed = state_->snapshot.supported &&
        state_->asset_refresh_requested && state_->asset_retry.due(millis()) &&
        state_->admission.available(*state_);
    portEXIT_CRITICAL(&state_->mux);
    return needed;
}

bool UpdateService::networkOperationActive() const
{
    if (!state_)
        return false;

    portENTER_CRITICAL(&state_->mux);
    const bool active =
        state_->admission.owner || state_->snapshot.busy;
    portEXIT_CRITICAL(&state_->mux);
    return active;
}

UpdateSnapshot UpdateService::snapshot() const
{
    UpdateSnapshot result;
    if (!state_)
        return result;
    portENTER_CRITICAL(&state_->mux);
    result = state_->snapshot;
    // A nested release check can finish before its enclosing asset refresh.
    // Report busy until the owner actually releases the generation.
    result.busy = result.busy || state_->admission.owner != 0;
    portEXIT_CRITICAL(&state_->mux);
    return result;
}

bool UpdateService::requestCheck()
{
    if (!state_)
        return false;
    portENTER_CRITICAL(&state_->mux);
    const bool accepted = state_->admission.available(*state_);
    if (accepted)
        state_->check_requested = true;
    portEXIT_CRITICAL(&state_->mux);
    return accepted;
}

bool UpdateService::requestInstall()
{
    return state_ && start_worker(*state_, WorkerAction::Install);
}

bool UpdateService::requestAssetRefresh()
{
    if (!state_ || !snapshot().supported ||
        !start_worker(*state_, WorkerAction::RefreshAssets))
        return false;
    return true;
}

void UpdateService::dismiss(bool ignore_version)
{
    if (!state_)
        return;
    char ignored[32] = {};
    portENTER_CRITICAL(&state_->mux);
    state_->snapshot.prompt_pending = false;
    state_->prompt_snoozed = !ignore_version;
    if (ignore_version)
    {
        strlcpy(ignored, state_->snapshot.latest_version, sizeof(ignored));
        strlcpy(state_->ignored_version, ignored, sizeof(state_->ignored_version));
    }
    else
        state_->prompt_snoozed_at_ms = millis();
    portEXIT_CRITICAL(&state_->mux);
    if (ignore_version && state_->preferences)
        state_->preferences->putString("otaIgnored", ignored);
}

bool UpdateService::consumePrompt()
{
    if (!state_)
        return false;
    portENTER_CRITICAL(&state_->mux);
    const bool pending = state_->snapshot.prompt_pending;
    state_->snapshot.prompt_pending = false;
    portEXIT_CRITICAL(&state_->mux);
    return pending;
}
