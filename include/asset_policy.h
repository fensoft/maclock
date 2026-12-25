#pragma once

#include <cstring>
#include <strings.h>
#include <vector>

struct ProjectAsset
{
    const char *path;
    const char *digest;
};

enum class AssetAction : unsigned char { Keep, Add, Replace, Conflict, Held, Repair };

inline bool writesAsset(AssetAction action)
{
    return action == AssetAction::Add || action == AssetAction::Replace ||
           action == AssetAction::Repair;
}

inline const char *projectDirectoryEnd(const char *path)
{
    if (!strncmp(path, "/clockface/", 11)) return strchr(path + 11, '/');
    if (!strncmp(path, "/loading/", 9)) return strchr(path + 9, '/');
    return nullptr;
}

// A failed read is not evidence that a file is missing.
template <class Inventory>
AssetAction assetAction(const char *path, const char *installed, const char *incoming,
                        const Inventory &bundled)
{
    if (!installed) return AssetAction::Add;
    if (!*installed) return AssetAction::Conflict;
    if (!strcmp(installed, incoming)) return AssetAction::Keep;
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
            // An unchanged or newly repaired layout must not regain stock
            // ownership while an edited sibling is absent from the receipt.
            for (auto it = first; it != last; ++it)
            {
                if (it->action == AssetAction::Replace || it->action == AssetAction::Keep)
                    it->action = AssetAction::Held;
                else if (it->action == AssetAction::Add)
                    it->action = AssetAction::Repair;
            }
        }
        first = last;
    }
    return conflicts;
}

enum class PreviousImage { Missing, Original, Modified };

// A removed image cannot be found by walking the new manifest. Check its
// old digest before changing the layout that still references it. A refresh
// never retires images, but must respect the same project conflicts.
template <class Entries, class Inventory, class Find, class Inspect>
size_t planProjectChanges(Entries &entries, const Inventory &previous,
                          bool refresh, Find find, Inspect inspect,
                          std::vector<const ProjectAsset *> &obsolete)
{
    struct Candidate { const ProjectAsset *image; const AssetAction *owner; };
    std::vector<Candidate> candidates;
    for (const auto &asset : previous)
    {
        if (!asset.path || !asset.digest || find(asset.path)) continue;
        const char *end = projectDirectoryEnd(asset.path);
        if (!end || end != strrchr(asset.path, '/')) continue;
        const auto *extension = strrchr(end, '.');
        if (!extension || strcasecmp(extension, ".png")) continue;

        const char *leaf = !strncmp(asset.path, "/loading/", 9)
            ? "loading.json" : "clockface.json";
        const size_t prefix = end - asset.path + 1;
        char owner[192];
        if (prefix + strlen(leaf) >= sizeof(owner)) continue;
        memcpy(owner, asset.path, prefix);
        strcpy(owner + prefix, leaf);
        auto *project = find(owner);
        if (!project || project->action != AssetAction::Replace) continue;
        const auto status = inspect(asset);
        if (status == PreviousImage::Modified)
            project->action = AssetAction::Conflict;
        else if (!refresh && status == PreviousImage::Original)
            candidates.push_back({&asset, &project->action});
    }

    const size_t conflicts = preserveEditedProjects(entries);
    // Resolve only after all siblings have voted. The sorted manifest and
    // previous inventory remain stable until staging is complete.
    obsolete.clear();
    for (const auto &candidate : candidates)
        if (*candidate.owner == AssetAction::Replace)
            obsolete.push_back(candidate.image);
    return conflicts;
}
