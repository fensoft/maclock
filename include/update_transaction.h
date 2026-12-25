#pragma once
#include <stdint.h>

enum class AssetPhase : uint8_t {
    Idle, Preparing, Staged, PendingBoot, Committed, RolledBack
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
    }
    return BootAction::None;
}
