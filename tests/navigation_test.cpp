#include "ui/navigation.h"
#include <initializer_list>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

using S = UiState;
using namespace navigation;

int main()
{
    for (auto editor : {S::SetDateTime, S::AlarmEditor, S::TimerEditor})
    {
        const auto target = editor == S::SetDateTime ? S::BootOptions : S::Normal;
        for (auto action : {Exit::Save, Exit::Cancel, Exit::Back})
        {
            const auto result = leaveEditor(editor, action);
            assert(result.next == target);
            assert(result.commit == (action == Exit::Save));
        }
        // Never interrupt the initial frame before the draft exists.
        auto first = alerts(editor, S::Normal, S::None, S::Normal, false);
        assert(!first.alarm && !first.timer && !first.resume);
        auto active = alerts(editor, editor, S::None, S::Normal, false);
        assert(active.alarm && active.timer && active.returnTo == editor);
        for (auto alert : {S::AlarmRinging, S::TimerFinished})
        {
            auto blocked = alerts(alert, editor, S::None, editor, false);
            assert(!blocked.timer && !blocked.alarm);
            auto resumed = alerts(editor, alert, S::None, active.returnTo, false);
            assert(resumed.resume && resumed.alarm && resumed.timer);
            assert(!alerts(editor, alert, S::None, S::Normal, false).resume);
        }
        auto leaving = alerts(editor, editor, target, editor, false);
        assert(!leaving.alarm && !leaving.timer);
    }
    const auto setup = alerts(S::BootOptions, S::BootOptions, S::None, S::Normal, false);
    assert(!setup.alarm && setup.timer && setup.returnTo == S::Normal);
    for (auto state : {S::Normal, S::Emulator, S::AlarmEditor})
    {
        auto busy = alerts(state, state, S::None, S::Normal, true);
        assert(!busy.alarm && !busy.timer);
        auto idle = alerts(state, state, S::None, S::Normal, false);
        assert(idle.alarm == (state != S::Emulator));
        assert(idle.timer == idle.alarm);
    }
}
