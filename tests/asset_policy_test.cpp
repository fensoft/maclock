#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "asset_policy.h"

int main()
{
    const ProjectAsset bundled[] = {
        {"/clockface/mac/clockface.json", "old"},
        {"/loading/mac/icon.png", "old"},
    };
    for (const auto &asset : bundled)
    {
        assert(writesAsset(assetAction(asset.path, nullptr, "new", bundled)));
        assert(writesAsset(assetAction(asset.path, "old", "new", bundled)));
        assert(!writesAsset(assetAction(asset.path, "edited", "new", bundled)));
        assert(!writesAsset(assetAction(asset.path, "new", "new", bundled)));
        assert(!writesAsset(assetAction(asset.path, "", "new", bundled)));
    }
    assert(!writesAsset(assetAction("/loading/mine/icon.png", "custom", "new", bundled)));
    assert(!writesAsset(assetAction("/clockface/mine/clockface.json", "custom", "new", bundled)));
    assert(canRetireProjectImage(bundled[1], false, true, false));
    assert(!canRetireProjectImage(bundled[1], true, true, false));
    assert(!canRetireProjectImage(bundled[1], false, false, false));
    assert(!canRetireProjectImage(bundled[1], false, true, true));
    assert(!canRetireProjectImage(bundled[0], false, true, false));
    assert(!canRetireProjectImage({"/downloaded/a.png", "old"}, false, true, false));
    assert(writesAsset(assetAction("/startup.mp3", "old", "new", bundled)));
}
