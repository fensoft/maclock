#include "configuration_archive_state.h"

using namespace archive_detail;

void ConfigurationArchive::begin(
    ControlPanelEventSink &events)
{
    if (!state_)
        state_ = new State();
    cancelUpload();
    state_->events = &events;
}

bool ConfigurationArchive::recoveryPending()
{
    return LittleFS.exists(kRestoreJournal);
}

bool ConfigurationArchive::recover(ControlPanelEventSink &events)
{
    if (recoveryPending() && !rollback_restore(events, true))
        return false;
    remove_tree(kRestoreRoot);
    return true;
}

void ConfigurationArchive::cancelUpload()
{
    if (!state_) return;
    state_->blocked_by_update = false;
    state_->upload.cancel();
}
