#pragma once
#include "asset_policy.h"

static constexpr char kFirmwareName[] =
    "maclock-lolin-s3-firmware.bin";
static constexpr char kAssetsName[] =
    "maclock-lolin-s3-assets.zip";
static constexpr char kDownloadedPrefix[] = "/downloaded/";
static constexpr char kScreensaverPrefix[] = "/screensaver/";
static constexpr char kAssetTemporaryPath[] =
    "/.maclock-asset.tmp";
bool protected_user_path(const char *path)
{
    if (!path)
        return false;
    if (strcasecmp(path, "/downloaded") == 0 ||
        strncasecmp(
            path, kDownloadedPrefix,
            sizeof(kDownloadedPrefix) - 1) == 0 ||
        strcasecmp(path, "/screensaver") == 0 ||
        strncasecmp(
            path, kScreensaverPrefix,
            sizeof(kScreensaverPrefix) - 1) == 0 ||
        strcasecmp(path, "/vMac.ROM") == 0 || path[1] == '.')
    {
        return true;
    }

    // Uploaded sounds, slideshow photos, and Mini vMac media are
    // user-managed and must survive release-asset reconciliation.
    return strlen(path) == strlen("/disk1.dsk") &&
           strncasecmp(path, "/disk", strlen("/disk")) == 0 &&
           path[5] >= '1' && path[5] <= '9' &&
           strcasecmp(path + 6, ".dsk") == 0;
}

bool valid_asset_path(const char *path)
{
    const size_t length = path ? strlen(path) : 0;
    if (!path || path[0] != '/' || path[1] == '\0' ||
        protected_user_path(path) || strstr(path, "/.") || strchr(path, ':') ||
        strstr(path, "..") || strchr(path, '\\') ||
        strstr(path, "//") ||
        strcmp(path, kAssetTemporaryPath) == 0 ||
        length >= 192 || path[length - 1] == '/')
    {
        return false;
    }
    for (const char *p = path; *p; ++p)
        if (static_cast<unsigned char>(*p) < 32) return false;
    return true;
}

uint16_t read_u16(const uint8_t *data)
{
    return static_cast<uint16_t>(data[0]) |
           (static_cast<uint16_t>(data[1]) << 8);
}

uint32_t read_u32(const uint8_t *data)
{
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}

bool equals_digest(const String &left, const char *right)
{
    return right && left.length() == 64 &&
           left.equalsIgnoreCase(right);
}

// Borrow immutable strings and object handles for the manifest lifetime.
// ZIP order is independent of manifest order; UINT16_MAX is never an ordinal.
struct ManifestEntry
{
    const char *path;
    JsonObjectConst file;
    uint16_t archive_order = UINT16_MAX;
    AssetAction action = AssetAction::Keep;
};

using ManifestIndex = std::vector<ManifestEntry>;

static ManifestEntry *find_manifest_file(ManifestIndex &index, const char *path)
{
    auto it = std::lower_bound(index.begin(), index.end(), path,
        [](const ManifestEntry &entry, const char *key) { return strcmp(entry.path, key) < 0; });
    return it != index.end() && !strcmp(it->path, path) ? &*it : nullptr;
}
