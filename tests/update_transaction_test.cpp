#ifdef NDEBUG
#undef NDEBUG
#endif
#include "update_transaction.h"
#include <cassert>
int main()
{
    using P = AssetPhase;
    using A = BootAction;
    assert(assetBootAction(P::Preparing, false, false) == A::Discard); // Wi-Fi loss
    assert(assetBootAction(P::Staged, false, true) == A::Discard); // no boot request
    assert(assetBootAction(P::PendingBoot, false, false) == A::Restore); // old or newer image
    assert(assetBootAction(P::PendingBoot, false, true) == A::Activate);
    assert(assetBootAction(P::PendingBoot, true, false) == A::Activate);
    assert(assetBootAction(P::Committed, false, true) == A::Finalize);
    assert(assetBootAction(P::RolledBack, false, false) == A::Discard);
    // A standalone refresh has no previous firmware slot to trigger rollback.
    assert(assetBootAction(P::RollingBack, true, true) == A::Restore);
    assert(assetBootAction(P::RollingBack, true, false) == A::Restore);
}
