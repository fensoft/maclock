#pragma once
#include <stdint.h>

// The index exists from OTA staging until commit or rollback cleanup.
// During download the panel is stopped; it can reopen before reboot.
constexpr char kBatchIndex[] = "/.ota/index";
constexpr char kProjectUpdatePending[] = "Restart Maclock to finish the asset update before editing projects";

enum class AssetPhase : uint8_t {
    // Persisted in NVS; append new phases without renumbering existing ones.
    Idle, Preparing, Staged, PendingBoot, Committed, RolledBack, RollingBack
};
enum class BootAction { None, Discard, Activate, Restore, Finalize };

inline BootAction assetBootAction(AssetPhase phase, bool refresh, bool runningTarget)
{
    switch (phase)
    {
    case AssetPhase::Idle: return BootAction::None;
    case AssetPhase::Preparing:
    case AssetPhase::Staged:
    case AssetPhase::RolledBack: return BootAction::Discard;
    case AssetPhase::PendingBoot:
        return refresh || runningTarget ? BootAction::Activate : BootAction::Restore;
    case AssetPhase::Committed: return BootAction::Finalize;
    case AssetPhase::RollingBack: return BootAction::Restore;
    }
    return BootAction::None;
}
