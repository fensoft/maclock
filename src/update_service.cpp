#include "update_operations.h"

using namespace update_detail;

void UpdateService::State::run(WorkerAction action)
{
    if (action == WorkerAction::Check)
        perform_check(*this);
    else if (action == WorkerAction::Install)
    {
#ifdef MACLOCK_LOCAL
        set_error(
            *this,
            "Firmware installation is unavailable in the simulator");
#else
        perform_install(*this);
#endif
    }
    else if (action == WorkerAction::RefreshAssets)
    {
#ifdef MACLOCK_LOCAL
        set_error(
            *this,
            "Asset refresh is unavailable in the simulator");
#else
        perform_asset_refresh(*this);
#endif
    }
}



namespace update_detail
{
void copy_text(char *destination, size_t size, const String &text)
{
    if (!destination || !size)
        return;
    strlcpy(destination, text.c_str(), size);
}

void copy_text(
    char *destination, size_t size, const char *text)
{
    if (!destination || !size)
        return;
    strlcpy(destination, text ? text : "", size);
}

void set_stage(
    UpdateService::State &state, UpdateStage stage,
    const char *message, uint8_t progress)
{
    portENTER_CRITICAL(&state.mux);
    state.snapshot.stage = stage;
    state.snapshot.busy =
        stage == UpdateStage::Checking ||
        stage == UpdateStage::DownloadingAssets ||
        stage == UpdateStage::InstallingAssets ||
        stage == UpdateStage::DownloadingFirmware ||
        stage == UpdateStage::UploadingFirmware;
    state.snapshot.progress = progress;
    copy_text(
        state.snapshot.message,
        sizeof(state.snapshot.message), message);
    portEXIT_CRITICAL(&state.mux);
}

void set_error(UpdateService::State &state, const String &error)
{
    portENTER_CRITICAL(&state.mux);
    state.snapshot.stage = UpdateStage::Error;
    state.snapshot.busy = false;
    state.snapshot.progress = 0;
    copy_text(
        state.snapshot.message,
        sizeof(state.snapshot.message), error);
    portEXIT_CRITICAL(&state.mux);
}

void set_progress(
    UpdateService::State &state, UpdateStage stage,
    uint8_t progress, const char *message)
{
    portENTER_CRITICAL(&state.mux);
    state.snapshot.stage = stage;
    state.snapshot.busy = true;
    state.snapshot.progress = progress;
    copy_text(
        state.snapshot.message,
        sizeof(state.snapshot.message), message);
    portEXIT_CRITICAL(&state.mux);
}


} // namespace update_detail
