#pragma once

#include "update_service.h"
#include "asset_health.h"
#include "update_admission.h"
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

#ifndef MACLOCK_LOCAL
#include <esp_app_desc.h>
#include <esp_app_format.h>
static constexpr size_t kFirmwarePrefixSize =
    sizeof(esp_image_header_t) +
    sizeof(esp_image_segment_header_t) +
    sizeof(esp_app_desc_t);
#endif

enum class WorkerAction : uint8_t
{
    None,
    Check,
    Install,
    RefreshAssets
};

struct UpdateService::State
{
    mutable portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    Preferences *preferences = nullptr;
    UpdateSnapshot snapshot;
    UpdateAdmission admission;
    WorkerAction requested_action = WorkerAction::None;
    void run(WorkerAction action);
    bool check_requested = true;
    bool recovery_ok = true;
    AssetRetry asset_retry;
    bool asset_refresh_requested = false;
    bool first_check_complete = false;
    bool pending_verify = false;
    bool mounted = false;
    uint32_t last_check_ms = 0;
    bool prompt_snoozed = false;
    uint32_t prompt_snoozed_at_ms = 0;
    char ignored_version[32] = {};
    String release_etag;
    String manifest_url;
    String firmware_url;
    String assets_url;
#ifndef MACLOCK_LOCAL
    uint32_t manual_generation = 0;
    bool manual_upload = false;
    size_t manual_written = 0;
    bool manual_update_started = false;
    size_t manual_prefix_length = 0;
    uint8_t manual_prefix[kFirmwarePrefixSize] = {};
#endif
};
