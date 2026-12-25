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
    // No owner replacement means no retirement, even in a full update.
    struct Entry { const char *path; AssetAction action; };
    for (auto action : {AssetAction::Add, AssetAction::Keep, AssetAction::Conflict})
    {
        std::vector<Entry> entries = {{"/loading/mac/loading.json", action}};
        std::vector<const ProjectAsset *> obsolete;
        const ProjectAsset old[] = {
            {"/loading/mac/icon.png", "stock"},
            {"/loading/mac/old.json", "stock"},
            {"/downloaded/a.png", "stock"},
            {"/clockface/gone/icon.png", "stock"},
        };
        planProjectChanges(entries, old, false, [&](const char *name) {
            return !strcmp(name, entries.front().path) ? &entries.front() : nullptr;
        }, [](const ProjectAsset &) {
            assert(false && "Unrelated files must not be inspected");
            return PreviousImage::Original;
        }, obsolete);
        assert(obsolete.empty());
    }
    assert(writesAsset(assetAction("/startup.mp3", "old", "new", bundled)));
}
