#pragma once
#include "update_service_internal.h"
#include "update_format.h"
#include <HTTPClient.h>
#include <NetworkClient.h>
#ifndef MACLOCK_LOCAL
#include "verified_network_client.h"
#endif

namespace update_detail
{
inline constexpr uint32_t kNetworkTimeoutMs = 30000;
void copy_text(char *destination, size_t size, const String &text);
void copy_text(char *destination, size_t size, const char *text);
void set_stage(
    UpdateService::State &state, UpdateStage stage,
    const char *message, uint8_t progress = 0);
void set_error(UpdateService::State &state, const String &error);
void set_progress(
    UpdateService::State &state, UpdateStage stage,
    uint8_t progress, const char *message);
bool perform_check(UpdateService::State &state);
bool begin_http(
    HTTPClient &http, NetworkClient &client,
    const String &url, bool follow_redirects = true);
bool fetch_text(
    const String &url, String &payload, String &error);

#ifndef MACLOCK_LOCAL
void set_http_connection_error(
    String &error, const char *prefix, int response,
    VerifiedNetworkClient &client);
bool resolve_download_url(
    const String &source_url, String &download_url,
    String &error);
bool validate_firmware_prefix(
    const uint8_t *data, size_t length, String &error);
bool validate_ota_partitions(size_t firmware_size, String &error);
bool hash_file(const char *path, String &digest);
bool install_assets(
    UpdateService::State &state, ManifestIndex &manifest_index,
    JsonObjectConst assets, const String &assets_url,
    String &error, const String &payload, const char *target, bool refresh);
bool perform_install(UpdateService::State &state);
bool perform_asset_refresh(UpdateService::State &state);
#endif

} // namespace update_detail
