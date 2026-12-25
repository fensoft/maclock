#include "wifi_mode_internal.h"
#include <WiFi.h>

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

void WifiService::startPortal()
{
    if (state_->portal_active)
        return;

    if (!pause())
    {
        state_->set_status("Wi-Fi busy - try again");
        return;
    }
    state_->configure_portal_routes();
    WiFi.mode(WIFI_STA);
    delay(50);
    state_->scan_detected_networks();
    WiFi.mode(WIFI_AP);
    const bool access_point_started = WiFi.softAP(kSetupSsid);
    delay(100);
    if (access_point_started)
    {
        state_->dns_server.start(53, "*", WiFi.softAPIP());
        state_->web_server.begin();
        state_->portal_server_active = true;
    }
    state_->portal_active = true;

    state_->lock_state();
    state_->snapshot.portal_active = true;
    state_->snapshot.connected = false;
    state_->snapshot.services_ready = false;
    copy_text(state_->snapshot.status,
              access_point_started
                  ? "Connect to Maclock Setup"
                  : "Could not start setup network");
    state_->unlock_state();
}

void WifiService::processPortal()
{
    if (!state_->portal_active)
        return;
    if (!state_->portal_server_active)
        return;
    state_->dns_server.processNextRequest();
    state_->web_server.handleClient();
}

void WifiService::stopPortal()
{
    if (!state_->portal_active)
        return;
    if (state_->portal_server_active)
    {
        state_->dns_server.stop();
        state_->web_server.stop();
        state_->portal_server_active = false;
    }
    WiFi.softAPdisconnect(true);
    state_->portal_active = false;

    state_->lock_state();
    state_->snapshot.portal_active = false;
    state_->unlock_state();
    resume();
}
