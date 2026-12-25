#ifdef MACLOCK_UPDATE_INSTALL_FRAGMENT
bool valid_sha256(const char *text)
{
    return strlen(text) == 64 && strspn(text, "0123456789abcdefABCDEF") == 64;
}

bool validate_manifest(
    JsonDocument &manifest, const char *expected_version,
    String &error)
{
    const String version = manifest["version"] | "";
    if ((manifest["schema"] | 0) != 1 || !version.length() || version.length() >= 32 ||
        !version.equalsIgnoreCase(expected_version))
    {
        error = "Release and update manifest versions differ";
        return false;
    }
    if (strcmp(
            manifest["board"] | "", MACLOCK_BOARD_ID) != 0 ||
        (manifest["partitionSchema"] | 0) !=
            MACLOCK_PARTITION_SCHEMA ||
        (manifest["assetSchema"] | 0) !=
            MACLOCK_ASSET_SCHEMA)
    {
        error = "This release is not compatible with this Maclock";
        return false;
    }
    JsonObjectConst firmware = manifest["firmware"];
    JsonObjectConst assets = manifest["assets"];
    if (strcmp(firmware["name"] | "", kFirmwareName) != 0 ||
        strcmp(assets["name"] | "", kAssetsName) != 0 ||
        (firmware["size"] | 0U) == 0 ||
        (assets["size"] | 0U) == 0 ||
        (firmware["size"] | 0U) > kAppSlotSize ||
        !valid_sha256(firmware["sha256"] | "") ||
        !valid_sha256(assets["sha256"] | "") ||
        !assets["files"].size() || assets["files"].size() > UINT16_MAX ||
        !assets["files"].is<JsonArrayConst>())
    {
        error = "The update manifest is incomplete";
        return false;
    }
    std::vector<String> manifest_paths;
    for (JsonObjectConst file :
         assets["files"].as<JsonArrayConst>())
    {
        const char *path = file["path"] | "";
        if (!valid_asset_path(path) ||
            !valid_sha256(file["sha256"] | "") ||
            !file["size"].is<uint32_t>() || !file["compressedSize"].is<uint32_t>() ||
            (file["compressedSize"] | 0U) > (assets["size"] | 0U) ||
            ((file["method"] | 99) == 0 &&
             (file["compressedSize"] | 0U) != (file["size"] | 0U)) ||
            (file["method"] | 99) > 8 ||
            ((file["method"] | 99) != 0 &&
             (file["method"] | 99) != 8))
        {
            error = "The update manifest contains an unsafe asset";
            return false;
        }
        for (const String &other : manifest_paths)
        {
            if (other == path)
            {
                error =
                    "The update manifest contains duplicate assets";
                return false;
            }
        }
        manifest_paths.emplace_back(path);
    }
    return true;
}

#endif
