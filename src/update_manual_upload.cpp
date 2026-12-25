#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include "update_operations.h"
#ifndef MACLOCK_LOCAL
#include <Update.h>
#endif
using namespace update_detail;
#endif

#ifndef MACLOCK_LOCAL
namespace
{
bool close_manual_upload(
    UpdateService::State &state, bool success, const String &message)
{
    // Capture the SDK error in message before abort can replace it.
    if (!success && state.manual_update_started && Update.isRunning())
        Update.abort();
    portENTER_CRITICAL(&state.mux);
    state.admission.finish(state.manual_generation);
    state.manual_upload = false;
    state.manual_update_started = false;
    state.manual_prefix_length = 0;
    state.manual_written = 0;
    state.snapshot.stage = success ? UpdateStage::ReadyToReboot : UpdateStage::Error;
    state.snapshot.busy = false;
    state.snapshot.progress = success ? 100 : 0;
    state.snapshot.reboot_required = success;
    copy_text(state.snapshot.message, sizeof(state.snapshot.message), message);
    portEXIT_CRITICAL(&state.mux);
    return success;
}
} // namespace
#endif

bool UpdateService::beginManualFirmware(const char *filename)
{
    const size_t filename_length =
        filename ? strlen(filename) : 0;
    if (!state_ || filename_length < 4 ||
        strcasecmp(
            filename + filename_length - 4, ".bin") != 0)
    {
        return false;
    }
#ifdef MACLOCK_LOCAL
    set_error(
        *state_,
        "Firmware upload is unavailable in the simulator");
    return false;
#else
    portENTER_CRITICAL(&state_->mux);
    const auto generation = state_->admission.reserve(*state_);
    if (!generation)
    {
        portEXIT_CRITICAL(&state_->mux);
        return false;
    }
    state_->manual_generation = generation;
    state_->snapshot.changed_assets = 0;
    state_->snapshot.project_conflicts = 0;
    state_->manual_upload = true;
    state_->snapshot.assets_only = false;
    state_->snapshot.prompt_pending = false;
    state_->snapshot.busy = true;
    state_->snapshot.stage = UpdateStage::UploadingFirmware;
    state_->snapshot.progress = 0;
    copy_text(state_->snapshot.message, sizeof(state_->snapshot.message),
              "Uploading firmware");
    state_->manual_written = 0;
    state_->manual_update_started = false;
    state_->manual_prefix_length = 0;
    portEXIT_CRITICAL(&state_->mux);
    String partition_error;
    if (!validate_ota_partitions(1, partition_error))
    {
        return close_manual_upload(*state_, false, partition_error);
    }
    return true;
#endif
}

bool UpdateService::writeManualFirmware(
    const uint8_t *data, size_t length)
{
#ifdef MACLOCK_LOCAL
    (void)data;
    (void)length;
    return false;
#else
    if (!state_ || !state_->manual_upload)
        return false;
    if (!length)
        return true;
    if (!data)
        return close_manual_upload(*state_, false, "Missing firmware data");
    const size_t received = state_->manual_update_started
        ? state_->manual_written : state_->manual_prefix_length;
    if (length > kAppSlotSize - received)
        return close_manual_upload(*state_, false, "Firmware exceeds the OTA slot");
    if (!state_->manual_update_started)
    {
        const size_t required =
            kFirmwarePrefixSize - state_->manual_prefix_length;
        const size_t copied = length < required
                                  ? length
                                  : required;
        memcpy(
            state_->manual_prefix +
                state_->manual_prefix_length,
            data, copied);
        state_->manual_prefix_length += copied;
        data += copied;
        length -= copied;
        if (state_->manual_prefix_length <
            kFirmwarePrefixSize)
        {
            return true;
        }

        String error;
        if (!validate_firmware_prefix(
                state_->manual_prefix,
                state_->manual_prefix_length, error) ||
            !Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
        {
            return close_manual_upload(
                *state_, false,
                error.length() ? error : Update.errorString());
        }
        state_->manual_update_started = true;
        const size_t prefix_written = Update.write(
            state_->manual_prefix,
            state_->manual_prefix_length);
        state_->manual_written = prefix_written;
        if (prefix_written != state_->manual_prefix_length)
            return close_manual_upload(*state_, false, Update.errorString());
    }
    if (!length)
        return true;
    const size_t written =
        Update.write(const_cast<uint8_t *>(data), length);
    state_->manual_written += written;
    if (written != length)
        return close_manual_upload(*state_, false, Update.errorString());
    return true;
#endif
}

bool UpdateService::finishManualFirmware()
{
#ifdef MACLOCK_LOCAL
    return false;
#else
    if (!state_ || !state_->manual_upload)
        return false;
    if (!state_->manual_update_started || state_->manual_written <= kFirmwarePrefixSize)
        return close_manual_upload(*state_, false, "The firmware image is incomplete");
    if (!Update.end(true))
        return close_manual_upload(*state_, false, Update.errorString());
    return close_manual_upload(*state_, true, "Firmware uploaded; reboot to finish");
#endif
}

void UpdateService::abortManualFirmware()
{
#ifndef MACLOCK_LOCAL
    if (!state_ || !state_->manual_upload)
        return;
    close_manual_upload(*state_, false, "Firmware upload was cancelled");
#endif
}

bool UpdateService::reboot()
{
    if (!state_)
        return false;
#ifdef MACLOCK_LOCAL
    return false;
#else
    if (!snapshot().reboot_required)
        return false;
    delay(100);
    ESP.restart();
    return true;
#endif
}
