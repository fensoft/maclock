#pragma once

#include <cstdint>
#include "asset_policy.h"

// A versioned list of sorted "sha256 path\n" records. Paths have already
// passed the manifest rules (including no newlines). The NVS digest covers
// the complete file, not just its individual records.
struct StockInventory
{
    static constexpr size_t header_size = 8;
    static constexpr size_t max_bytes = 1024U * 1024U; // same bound as the manifest
    std::vector<uint8_t> bytes = {'M','L','S','T','O','C','K','1'};
    std::vector<ProjectAsset> entries;

    StockInventory() = default;
    StockInventory(const StockInventory &) = delete;
    StockInventory &operator=(const StockInventory &) = delete;

    void append(const char *path, const char *digest, AssetAction action)
    {
        // Conflicted projects are omitted as a unit, including exact matches
        // and repairs. A later release may no longer list the edited file.
        if (action != AssetAction::Keep && action != AssetAction::Add &&
            action != AssetAction::Replace) return;
        bytes.insert(bytes.end(), digest, digest + 64);
        bytes.push_back(' ');
        bytes.insert(bytes.end(), path, path + strlen(path));
        bytes.push_back('\n');
    }

    // One-shot parse. Entries borrow storage from bytes, which must not
    // change during preflight. Expose no partial results on failure.
    template<class Allowed>
    bool parse(Allowed allowed)
    {
        entries.clear();
        if (bytes.size() < header_size || bytes.size() > max_bytes ||
            memcmp(bytes.data(), "MLSTOCK1", header_size) ||
            memchr(bytes.data(), 0, bytes.size()))
            return false;
        std::vector<ProjectAsset> parsed;
        char *cursor = reinterpret_cast<char *>(bytes.data()) + header_size;
        char *end = cursor + (bytes.size() - header_size);
        while (cursor < end)
        {
            if (end - cursor < 67 || cursor[64] != ' ') return false;
            cursor[64] = 0;
            if (strspn(cursor, "0123456789abcdefABCDEF") != 64) return false;
            char *path = cursor + 65;
            auto *newline = static_cast<char *>(memchr(path, '\n', end - path));
            if (!newline) return false;
            *newline = 0;
            if (!allowed(path) || (!parsed.empty() && strcmp(parsed.back().path, path) >= 0))
                return false;
            parsed.push_back({path, cursor});
            cursor = newline + 1;
        }
        entries.swap(parsed);
        return true;
    }
};
