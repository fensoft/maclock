#pragma once
#include "app_types.h"

namespace navigation
{
enum class Exit { Save, Cancel, Back };
struct EditorExit
{
    UiState next;
    bool commit;
};

constexpr EditorExit leaveEditor(UiState editor, Exit action)
{
    return {editor == UiState::SetDateTime ? UiState::BootOptions : UiState::Normal,
            action == Exit::Save};
}

struct AlertPolicy
{
    bool resume;
    bool alarm;
    bool timer;
    UiState returnTo;
};

// Only consume an alert once it can be shown. An editor needs one frame to
// populate its draft; after dismissal a queued alert may interrupt it again.
constexpr AlertPolicy alerts(UiState current, UiState last, UiState pending,
                             UiState returnTo, bool transferring)
{
    const bool resume = (last == UiState::AlarmRinging || last == UiState::TimerFinished) &&
                        current == returnTo;
    const bool editor = current == UiState::SetDateTime || current == UiState::AlarmEditor ||
                        current == UiState::TimerEditor || current == UiState::Plus;
    const bool ready = pending == UiState::None && !transferring &&
                       current != UiState::AlarmRinging && current != UiState::TimerFinished &&
                       current != UiState::Emulator && (!editor || current == last || resume);
    return {resume, ready && (current == UiState::Normal || editor), ready,
            editor ? current : UiState::Normal};
}
} // namespace navigation
