#include "wifi_mode_internal.h"

WifiModeSnapshot WifiService::snapshot()
{
    state_->lock_state();
    WifiModeSnapshot snapshot = state_->snapshot;
    if (!snapshot.enabled || !snapshot.connected)
    {
        snapshot.forecast_valid = false;
    }
    else if (snapshot.forecast_valid)
    {
        snapshot.forecast_age_seconds =
            (millis() - state_->last_forecast_ms) / 1000;
        if (snapshot.forecast_age_seconds >
            kForecastStaleSeconds)
        {
            snapshot.forecast_valid = false;
        }
    }
    state_->unlock_state();
    return snapshot;
}

bool WifiService::takeTimeSync(uint32_t &local_epoch)
{
    state_->lock_state();
    const uint32_t elapsed = millis() - state_->time_sync_ms;
    const bool pending = state_->time_sync_pending && elapsed < kForecastRefreshMs;
    state_->time_sync_pending = false;
    if (pending)
        local_epoch = state_->pending_local_epoch + elapsed / 1000;
    state_->unlock_state();
    return pending;
}

bool WifiService::pause()
{
    state_->lock_state();
    const bool busy = state_->restore_pending || state_->portal_active;
    state_->unlock_state();
    if (busy)
        return false;
    return state_->handoff.pause(state_->task != nullptr, 15000);
}

void WifiService::resume()
{
    state_->handoff.resume();
}
