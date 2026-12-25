#pragma once

#include <cstring>

struct ProjectAsset
{
    const char *path;
    const char *digest;
};

enum class AssetAction : unsigned char { Keep, Add, Replace, Conflict };

inline bool writesAsset(AssetAction action)
{
    return action == AssetAction::Add || action == AssetAction::Replace;
}

inline const char *projectDirectoryEnd(const char *path)
{
    if (!strncmp(path, "/clockface/", 11)) return strchr(path + 11, '/');
    if (!strncmp(path, "/loading/", 9)) return strchr(path + 9, '/');
    return nullptr;
}

// A failed read is not evidence that a file is missing.
template <size_t N>
AssetAction assetAction(const char *path, const char *installed, const char *incoming,
                        const ProjectAsset (&bundled)[N])
{
    if (!installed) return AssetAction::Add;
    if (!*installed) return AssetAction::Conflict;
    if (!strcmp(installed, incoming)) return AssetAction::Keep;
    if (strncmp(path, "/clockface/", 11) && strncmp(path, "/loading/", 9))
        return AssetAction::Replace;
    for (const auto &asset : bundled)
        if (asset.path && !strcmp(asset.path, path) && asset.digest && !strcmp(asset.digest, installed))
            return AssetAction::Replace;
    return AssetAction::Conflict;
}

// The validated manifest is sorted by path. Keep a locally edited project
// together: a new JSON could orphan an edited image, and vice versa.
// Still allow missing files to be repaired. The trailing slash separates
// adjacent IDs such as "mac" and "mac2".
template <typename Entries>
size_t preserveEditedProjects(Entries &entries)
{
    size_t conflicts = 0;
    for (auto first = entries.begin(); first != entries.end();)
    {
        const char *end = projectDirectoryEnd(first->path);
        if (!end)
        {
            ++first;
            continue;
        }
        const size_t length = end - first->path + 1;
        auto last = first;
        bool edited = false;
        while (last != entries.end() && !strncmp(first->path, last->path, length))
        {
            edited |= last->action == AssetAction::Conflict;
            ++last;
        }
        if (edited)
        {
            ++conflicts;
            for (auto it = first; it != last; ++it)
                if (it->action == AssetAction::Replace)
                    it->action = AssetAction::Keep;
        }
        first = last;
    }
    return conflicts;
}

// Retire only old project PNGs whose owning JSON is itself being upgraded.
// Missing or edited projects, user copies, and paths outside this inventory
// are intentionally left alone. No scan of the device root is needed.
inline bool canRetireProjectImage(const ProjectAsset &asset, bool inNextRelease,
                                  bool upgradingOwner, bool refresh)
{
    if (refresh || inNextRelease || !upgradingOwner || !asset.path || !asset.digest)
        return false;
    const char *path = asset.path;
    if (strncmp(path, "/clockface/", 11) && strncmp(path, "/loading/", 9))
        return false;
    const size_t size = strlen(path);
    return size > 4 && !strcmp(path + size - 4, ".png");
}
