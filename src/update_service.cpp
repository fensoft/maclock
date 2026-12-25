#define MACLOCK_UPDATE_COMBINED_SOURCE
#include "update_release_check.cpp"
#include "update_install.cpp"
} // namespace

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

#include "update_facade.cpp"
#include "update_manual_upload.cpp"
