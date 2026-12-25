#include "update_operations.h"
#include "boot_health.h"
#include "maclock_version.h"
#ifndef MACLOCK_LOCAL
#include "update_journal.h"
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <mbedtls/platform.h>
namespace
{
void *tls_psram_calloc(size_t count, size_t size)
{
    void *memory = heap_caps_calloc(
        count, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!memory)
        memory = heap_caps_calloc(
            count, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return memory;
}

void tls_psram_free(void *memory)
{
    heap_caps_free(memory);
}
} // namespace
#endif

using namespace update_detail;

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
