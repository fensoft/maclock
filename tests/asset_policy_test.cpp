#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "asset_policy.h"
#include "asset_inventory.h"

int main()
{
    const char *sha = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    // A refresh of the same version must not claim the unchanged layout
    // of an edited project. A later upgrade could omit the edited image.
    for (auto layout : {AssetAction::Keep, AssetAction::Add, AssetAction::Replace})
    {
        struct Entry { const char *path; AssetAction action; };
        std::vector<Entry> refresh = {
            {"/clockface/mac/clockface.json", layout},
            {"/clockface/mac/image.png", AssetAction::Conflict},
            {"/clockface/mac2/clockface.json", AssetAction::Keep},
        };
        assert(preserveEditedProjects(refresh) == 1);
        assert(writesAsset(refresh.front().action) == (layout == AssetAction::Add));
        StockInventory receipt;
        for (const auto &entry : refresh) receipt.append(entry.path, sha, entry.action);
        assert(receipt.parse([](const char *) { return true; }));
        assert(assetAction(refresh.front().path, sha, "new-layout", receipt.entries)
               == AssetAction::Conflict);
        assert(assetAction(refresh.back().path, sha, "new-layout", receipt.entries)
               == AssetAction::Replace);
    }

    StockInventory inventory;
    inventory.append("/clockface/a/clockface.json", sha, AssetAction::Keep);
    inventory.append("/clockface/b/image.png", sha, AssetAction::Conflict);
    inventory.append("/clockface/b/clockface.json", sha, AssetAction::Held);
    inventory.append("/loading/c/image.png", sha, AssetAction::Add);
    inventory.append("/startup.mp3", sha, AssetAction::Replace);
    auto bytes = inventory.bytes;
    auto allowed = [](const char *name) { return name[0] == '/' && name[1] != '.'; };
    assert(inventory.parse(allowed) && inventory.entries.size() == 3);
    assert(assetAction("/clockface/a/clockface.json", sha, "next", inventory.entries) ==
           AssetAction::Replace);
    assert(assetAction("/clockface/b/clockface.json", sha, "next", inventory.entries) ==
           AssetAction::Conflict);
    assert(!strcmp(inventory.entries.back().path, "/startup.mp3"));
    for (size_t i : {size_t(0), size_t(8), bytes.size() - 1}) {
        StockInventory corrupt;
        corrupt.bytes = bytes;
        corrupt.bytes[i] = 0;
        assert(!corrupt.parse(allowed) && corrupt.entries.empty());
    }
    StockInventory truncated;
    truncated.bytes = bytes;
    truncated.bytes.pop_back();
    assert(!truncated.parse(allowed) && truncated.entries.empty());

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
    for (const char *name : {"/startup.mp3", "/fonts/Chicago.ttf", "/background.png"})
    {
        const ProjectAsset stock[] = {{name, "old"}};
        assert(assetAction(name, "old", "new", stock) == AssetAction::Replace);
        assert(assetAction(name, "edited", "new", stock) == AssetAction::Conflict);
        assert(assetAction(name, "unknown", "new", bundled) == AssetAction::Conflict);
        assert(assetAction(name, "new", "new", bundled) == AssetAction::Keep);
        assert(assetAction(name, nullptr, "new", bundled) == AssetAction::Add);
    }
}
