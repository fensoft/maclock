#ifdef MACLOCK_UPDATE_COMBINED_SOURCE
#ifndef MACLOCK_LOCAL
// Override Arduino's weak early confirmation hook, before setup() runs.
extern "C" bool verifyRollbackLater() { return true; }
#endif

bool UpdateService::begin(Preferences &preferences, bool mounted)
{
#ifndef MACLOCK_LOCAL
    static bool tls_allocator_configured = false;
    if (!tls_allocator_configured)
    {
        tls_allocator_configured =
            mbedtls_platform_set_calloc_free(
                tls_psram_calloc, tls_psram_free) == 0;
    }
#endif
    if (!state_)
        state_ = new State();
    state_->preferences = &preferences;
    state_->mounted = mounted;
    copy_text(
        state_->snapshot.current_version,
        sizeof(state_->snapshot.current_version),
        MACLOCK_VERSION);
    const String asset_version =
        preferences.getString("assetVer", "");
    copy_text(
        state_->snapshot.asset_version,
        sizeof(state_->snapshot.asset_version),
        asset_version);
    copy_text(state_->ignored_version, sizeof(state_->ignored_version),
              preferences.getString("otaIgnored", ""));
    state_->release_etag =
        preferences.getString("otaEtag", "");
#ifdef MACLOCK_LOCAL
    state_->snapshot.supported = false;
    state_->snapshot.stage = UpdateStage::Idle;
#else
    const esp_partition_t *running =
        esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state = ESP_OTA_IMG_UNDEFINED;
    if (running &&
        esp_ota_get_state_partition(running, &ota_state) ==
            ESP_OK &&
        ota_state == ESP_OTA_IMG_PENDING_VERIFY)
    {
        state_->pending_verify = true;
    }
    state_->recovery_ok = mounted && recover_batch(preferences, state_->pending_verify);
    if (!state_->recovery_ok)
    {
        state_->snapshot.supported = false;
        set_error(*state_, "Asset recovery incomplete; restart to retry");
        if (state_->pending_verify)
            esp_ota_mark_app_invalid_rollback_and_reboot();
        return false;
    }
    copy_text(state_->snapshot.asset_version, sizeof(state_->snapshot.asset_version),
              preferences.getString("assetVer", ""));
    const bool incomplete = !required_assets_present(preferences);
    const auto schema = preferences.getUChar("assetSchema", 0);
    // USB filesystem images predate completion records: a missing record
    // alone does not justify replacing an otherwise healthy offline set.
    state_->asset_refresh_requested = state_->recovery_ok &&
        (incomplete || (schema && schema != MACLOCK_ASSET_SCHEMA));
    if (state_->asset_refresh_requested)
        copy_text(state_->snapshot.message, sizeof(state_->snapshot.message),
                  "Assets incomplete; refresh when online");
#endif
    return mounted;
}

bool UpdateService::pendingValidation() const
{
    return state_ && state_->pending_verify;
}

bool UpdateService::confirmBoot(bool display, bool input, bool audio)
{
    if (!state_) return false;
    const bool ready = bootReady(state_->mounted, display, input, audio,
        state_->pending_verify, state_->recovery_ok && !state_->asset_refresh_requested);
#ifndef MACLOCK_LOCAL
    if (state_->pending_verify)
    {
        if (!ready)
        {
            esp_ota_mark_app_invalid_rollback_and_reboot();
            return false;
        }
        if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) return false;
        state_->pending_verify = false;
        auto &prefs = *state_->preferences;
        if (prefs.getUChar("otaPhase", 0) == static_cast<uint8_t>(AssetPhase::PendingBoot))
        {
            if (!commit_batch(prefs)) return false;
            copy_text(state_->snapshot.asset_version, sizeof(state_->snapshot.asset_version),
                      prefs.getString("assetVer", ""));
        }
    }
#endif
    return ready;
}

void UpdateService::tick(
    const WifiModeSnapshot &wifi,
    bool allow_device_prompt,
    bool allow_network_check)
{
    if (!state_)
        return;
    const uint32_t now = millis();
    if (allow_network_check && needsNetworkCheck(wifi))
        start_worker(*state_, WorkerAction::Check);
    portENTER_CRITICAL(&state_->mux);
    if (state_->admission.owner || state_->snapshot.reboot_required || !allow_device_prompt ||
        static_cast<int32_t>(
            state_->prompt_snoozed_until_ms - now) > 0)
    {
        state_->snapshot.prompt_pending = false;
    }
    else if (state_->snapshot.update_available &&
             strcasecmp(state_->snapshot.latest_version, state_->ignored_version) != 0)
    {
        state_->snapshot.prompt_pending = true;
    }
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
        !state_->admission.owner && !state_->snapshot.busy &&
        !state_->snapshot.reboot_required &&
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
        !state_->admission.owner && !state_->snapshot.busy &&
        !state_->snapshot.reboot_required;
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
    portEXIT_CRITICAL(&state_->mux);
    return result;
}

bool UpdateService::requestCheck()
{
    if (!state_)
        return false;
    portENTER_CRITICAL(&state_->mux);
    const bool accepted = !state_->admission.owner && !state_->snapshot.reboot_required;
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
    if (ignore_version)
    {
        copy_text(ignored, sizeof(ignored), state_->snapshot.latest_version);
        copy_text(state_->ignored_version, sizeof(state_->ignored_version), ignored);
    }
    else
        state_->prompt_snoozed_until_ms = millis() + kLaterIntervalMs;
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

#endif
