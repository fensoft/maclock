#ifdef MACLOCK_UPDATE_INSTALL_FRAGMENT
static bool needs_asset_write(const char *path, const char *incoming, bool report)
{
    String digest;
    if (!LittleFS.exists(path))
        return true;
    if (!hash_file(path, digest))
    {
        Serial.printf("Preserving unreadable asset: %s\n", path);
        return false;
    }
    if (equals_digest(digest, incoming))
        return false;
    const bool install = shouldInstallAsset(path, digest.c_str(), incoming, kBundledProjects);
    if (report && !install)
        Serial.printf("Preserving local project file: %s\n", path);
    return install;
}

bool install_assets(
    UpdateService::State &state,
    JsonObjectConst assets, const String &assets_url,
    String &error, const String &payload, const char *target, bool refresh)
{
    JsonArrayConst files = assets["files"].as<JsonArrayConst>();
    AssetBudget budget;
    budget.directory(); // /.ota
    std::vector<String> directories;
    uint16_t changed_before_download = 0;
    for (JsonObjectConst file : files)
    {
        const char *path = file["path"] | "";
        if (needs_asset_write(path, file["sha256"] | "", false))
        {
            ++changed_before_download;
            budget.add(file["size"] | 0U, sizeof(AssetRecord));
            for (const char *slash = strchr(path + 1, '/'); slash; slash = strchr(slash + 1, '/'))
            {
                const String directory = String(path).substring(0, slash - path);
                bool counted = false;
                for (const auto &known : directories)
                    if (directory == known) counted = true;
                if (!counted && !LittleFS.exists(directory.c_str()))
                {
                    budget.directory();
                    directories.push_back(directory);
                }
            }
        }
    }
    const size_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
    const size_t free_bytes = total > used ? total - used : 0;
    if (budget.peak() > free_bytes)
    {
        char detail[128];
        snprintf(detail, sizeof(detail), "LittleFS requires %llu bytes; %u available",
                 static_cast<unsigned long long>(budget.peak()), static_cast<unsigned>(free_bytes));
        error = detail;
        return false;
    }
    portENTER_CRITICAL(&state.mux);
    state.snapshot.changed_assets = changed_before_download;
    portEXIT_CRITICAL(&state.mux);

    if (!begin_batch(*state.preferences, refresh, target, payload, error))
        return false;
    fs::File index = LittleFS.open(kBatchIndex, "w");
    if (!index)
    {
        error = "Cannot create asset index";
        return false;
    }
    String download_url;
    if (!resolve_download_url(
            assets_url, download_url, error))
        return false;
    GithubNetworkClientSecure client;
    client.useSystemCertificateBundle();
    client.setHandshakeTimeout(30);
    HTTPClient http;
    if (!begin_http(http, client, download_url, false))
    {
        error = "Could not open the asset download";
        return false;
    }
    const int response = http.GET();
    if (response != HTTP_CODE_OK)
    {
        if (response < 0)
        {
            set_http_connection_error(
                error, "Asset download connection failed",
                response, client);
        }
        else
        {
            error = String("Asset download returned HTTP ") +
                    String(response);
        }
        http.end();
        return false;
    }
    const int content_length = http.getSize();
    const size_t expected_length = assets["size"] | 0U;
    if (content_length <= 0 ||
        static_cast<size_t>(content_length) != expected_length)
    {
        error = "The asset ZIP size does not match its manifest";
        http.end();
        return false;
    }
    NetworkClient *stream = http.getStreamPtr();
    if (!stream)
    {
        error = "The asset ZIP stream is unavailable";
        http.end();
        return false;
    }

    HashedStream input(
        *stream, expected_length,
        [](void *context, uint8_t progress)
        {
            auto &update_state =
                *static_cast<UpdateService::State *>(context);
            set_progress(
                update_state, UpdateStage::DownloadingAssets,
                progress, "Downloading LittleFS assets");
        },
        &state);
    size_t processed = 0;
    uint16_t changed = 0;
    bool central_directory = false;
    std::vector<String> archive_paths;


    while (input.remaining() >= 4)
    {
        uint8_t signature_bytes[4];
        if (!input.readExact(signature_bytes, sizeof(signature_bytes)))
        {
            error = "The asset ZIP ended unexpectedly";
            break;
        }
        const uint32_t signature = read_u32(signature_bytes);
        if (signature == 0x02014b50UL)
        {
            uint32_t central_signature = signature;
            size_t central_entries = 0;
            while (central_signature == 0x02014b50UL)
            {
                uint8_t central[42];
                if (!input.readExact(
                        central, sizeof(central)))
                {
                    error =
                        "The ZIP central directory was truncated";
                    break;
                }
                const uint16_t made_by =
                    read_u16(central);
                const uint16_t flags =
                    read_u16(central + 4);
                const uint16_t method =
                    read_u16(central + 6);
                const uint32_t compressed_size =
                    read_u32(central + 16);
                const uint32_t uncompressed_size =
                    read_u32(central + 20);
                const uint16_t name_length =
                    read_u16(central + 24);
                const uint16_t extra_length =
                    read_u16(central + 26);
                const uint16_t comment_length =
                    read_u16(central + 28);
                const uint32_t attributes =
                    read_u32(central + 34);
                if ((flags & 0x0009U) ||
                    (method != 0 && method != 8) ||
                    name_length == 0 ||
                    name_length >= 191 ||
                    extra_length > 4096 ||
                    comment_length > 4096 ||
                    compressed_size == UINT32_MAX ||
                    uncompressed_size == UINT32_MAX ||
                    (((made_by >> 8) == 3) &&
                     (((attributes >> 16) & 0xF000U) ==
                      0xA000U)))
                {
                    error =
                        "The ZIP central directory is unsafe";
                    break;
                }
                char central_name[192] = {};
                if (!input.readExact(
                        reinterpret_cast<uint8_t *>(
                            central_name),
                        name_length) ||
                    !input.discard(
                        extra_length + comment_length))
                {
                    error =
                        "The ZIP central directory was truncated";
                    break;
                }
                central_name[name_length] = '\0';
                String central_path =
                    central_name[0] == '/'
                        ? String(central_name)
                        : String("/") + central_name;
                JsonObjectConst central_file =
                    find_manifest_file(
                        files, central_path.c_str());
                if (central_file.isNull() ||
                    !valid_asset_path(
                        central_path.c_str()) ||
                    static_cast<uint16_t>(
                        central_file["method"] | 99) !=
                        method ||
                    static_cast<uint32_t>(
                        central_file["compressedSize"] |
                        UINT32_MAX) != compressed_size ||
                    static_cast<uint32_t>(
                        central_file["size"] | UINT32_MAX) !=
                        uncompressed_size)
                {
                    error =
                        "The ZIP central directory and manifest differ";
                    break;
                }
                ++central_entries;
                if (!input.readExact(
                        signature_bytes,
                        sizeof(signature_bytes)))
                {
                    error =
                        "The ZIP central directory was truncated";
                    break;
                }
                central_signature =
                    read_u32(signature_bytes);
            }
            if (!error.length() &&
                central_signature != 0x06054b50UL)
            {
                error =
                    "The ZIP end record is missing";
            }
            if (!error.length() &&
                !input.discard(input.remaining()))
            {
                error =
                    "The ZIP end record was truncated";
            }
            central_directory =
                !error.length() &&
                central_entries == files.size();
            break;
        }
        if (signature == 0x06054b50UL)
        {
            error = "The ZIP contains no central directory";
            break;
        }
        if (signature != 0x04034b50UL)
        {
            error = "The asset ZIP contains an invalid record";
            break;
        }

        uint8_t header[26];
        if (!input.readExact(header, sizeof(header)))
        {
            error = "The asset ZIP header was truncated";
            break;
        }
        const uint16_t flags = read_u16(header + 2);
        const uint16_t method = read_u16(header + 4);
        const uint32_t compressed_size = read_u32(header + 14);
        const uint32_t uncompressed_size = read_u32(header + 18);
        const uint16_t name_length = read_u16(header + 22);
        const uint16_t extra_length = read_u16(header + 24);
        if (read_u16(header) > 20 ||
            (flags & 0x0009U) || name_length == 0 ||
            name_length >= 191 || extra_length > 4096 ||
            compressed_size == UINT32_MAX ||
            uncompressed_size == UINT32_MAX)
        {
            error = "The asset ZIP uses an unsupported feature";
            break;
        }

        char archive_name[192] = {};
        if (!input.readExact(
                reinterpret_cast<uint8_t *>(archive_name),
                name_length) ||
            !input.discard(extra_length))
        {
            error = "The asset ZIP filename was truncated";
            break;
        }
        archive_name[name_length] = '\0';
        String path = archive_name[0] == '/'
                          ? String(archive_name)
                          : String("/") + archive_name;
        JsonObjectConst file =
            find_manifest_file(files, path.c_str());
        if (file.isNull() || !valid_asset_path(path.c_str()) ||
            static_cast<uint16_t>(file["method"] | 99) != method ||
            static_cast<uint32_t>(
                file["compressedSize"] | UINT32_MAX) !=
                compressed_size ||
            static_cast<uint32_t>(
                file["size"] | UINT32_MAX) !=
                uncompressed_size)
        {
            error = "The ZIP and asset manifest do not match";
            break;
        }
        for (const String &seen : archive_paths)
        {
            if (seen == path)
            {
                error = "The ZIP contains a duplicate asset";
                break;
            }
        }
        if (error.length())
            break;
        archive_paths.push_back(path);

        if (!needs_asset_write(path.c_str(), file["sha256"] | "", true))
        {
            if (!input.discard(compressed_size))
            {
                error = "An unchanged ZIP entry was truncated";
                break;
            }
        }
        else
        {
            const String staged = batch_path(changed++);
            fs::File output = LittleFS.open(staged.c_str(), "w");
            if (!output)
            {
                error =
                    "LittleFS has insufficient space for the update";
                break;
            }
            SHA256Builder hash;
            hash.begin();
            size_t written = 0;
            const bool copied =
                method == 0
                    ? copy_stored_entry(
                          input, output, compressed_size,
                          hash, written)
                    : inflate_entry(
                          input, output, compressed_size,
                          hash, written);
            output.close();
            hash.calculate();
            const String digest = hash.toString();
            if (!copied || written != uncompressed_size ||
                !equals_digest(digest, file["sha256"] | ""))
            {

                error =
                    "An asset failed decompression or verification";
                break;
            }
            AssetRecord record = {};
            strlcpy(record.path, path.c_str(), sizeof(record.path));
            strlcpy(record.digest, digest.c_str(), sizeof(record.digest));
            record.existed = LittleFS.exists(record.path);
            if (index.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record)) != sizeof(record))
            {
                error = "Cannot write asset index";
                break;
            }
        }

        ++processed;
    }

    const String zip_digest = input.finish();
    http.end();

    if (error.length())
        return false;
    if (!central_directory || processed != files.size() ||
        !equals_digest(zip_digest, assets["sha256"] | ""))
    {
        error = "The complete asset ZIP failed verification";
        return false;
    }

    index.close();
    fs::File check = LittleFS.open(kBatchIndex);
    if (!check || check.size() != changed * sizeof(AssetRecord) ||
        !state.preferences->putUInt("otaBytes", check.size()) ||
        !set_phase(*state.preferences, AssetPhase::Staged))
    {
        error = "Cannot seal the asset index";
        return false;
    }
    // A release describes files to install, not ownership of everything
    // else on the shared volume. Never sweep user projects or media.
    set_progress(
        state, UpdateStage::InstallingAssets, 100,
        "LittleFS assets staged");

    portENTER_CRITICAL(&state.mux);
    state.snapshot.changed_assets = changed;
    portEXIT_CRITICAL(&state.mux);
    return true;
}

#endif
