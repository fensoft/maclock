#pragma once

#include <cstring>

struct ProjectAsset
{
    const char *path;
    const char *digest;
};

// Missing files can be installed. Existing project files are replaceable
// only if we can prove they still match the running firmware's originals.
// A failed read is not evidence that a file is missing.
template <size_t N>
bool shouldInstallAsset(const char *path, const char *installed, const char *incoming,
                        const ProjectAsset (&bundled)[N])
{
    if (!installed)
        return true;
    if (!*installed || strcmp(installed, incoming) == 0)
        return false;
    if (strncmp(path, "/clockface/", 11) && strncmp(path, "/loading/", 9))
        return true;
    for (const auto &asset : bundled)
        if (asset.path && strcmp(asset.path, path) == 0)
            return strcmp(asset.digest, installed) == 0;
    return false;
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
