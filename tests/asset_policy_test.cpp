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
        assert(shouldInstallAsset(asset.path, nullptr, "new", bundled));
        assert(shouldInstallAsset(asset.path, "old", "new", bundled));
        assert(!shouldInstallAsset(asset.path, "edited", "new", bundled));
        assert(!shouldInstallAsset(asset.path, "new", "new", bundled));
        assert(!shouldInstallAsset(asset.path, "", "new", bundled));
    }
    assert(!shouldInstallAsset("/loading/mine/icon.png", "custom", "new", bundled));
    assert(!shouldInstallAsset("/clockface/mine/clockface.json", "custom", "new", bundled));
    assert(shouldInstallAsset("/startup.mp3", "old", "new", bundled));
}
