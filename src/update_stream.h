#pragma once

// The caller supplies a sequential hashed reader and a staging sink. No
// live path is published until the final directory and digest both pass.
template<class Reader, class Sink>
bool verify_asset_stream(Reader &input, JsonObjectConst assets, String &error, Sink consume)
{
    JsonArrayConst files = assets["files"].as<JsonArrayConst>();
    size_t processed = 0;
    const size_t total = input.remaining();
    if (total != (assets["size"] | 0U))
    {
        error = "Unexpected asset stream length";
        return false;
    }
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
            const size_t central_start = total - input.remaining() - 4;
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
                if ((flags & ~0x0800U) ||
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
                if (central_entries >= archive_paths.size() ||
                    archive_paths[central_entries] != central_path ||
                    strlen(central_name) != name_length || central_name[0] == '/' ||
                    central_file.isNull() ||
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
            const size_t central_size = total - input.remaining() - 4 - central_start;
            uint8_t end[18];
            if (!error.length() &&
                (!input.readExact(end, sizeof(end)) || input.remaining() ||
                 read_u32(end) || read_u16(end + 4) != central_entries ||
                 read_u16(end + 6) != central_entries || read_u32(end + 8) != central_size ||
                 read_u32(end + 12) != central_start || read_u16(end + 16)))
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
            (flags & ~0x0800U) || name_length == 0 ||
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
        if (strlen(archive_name) != name_length || archive_name[0] == '/' ||
            file.isNull() || !valid_asset_path(path.c_str()) ||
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

        if (!consume(path, file, method, compressed_size, uncompressed_size))
        {
            if (!error.length()) error = "An asset failed verification";
            break;
        }

        ++processed;
    }

    const String zip_digest = input.finish();


    if (error.length())
        return false;
    if (!central_directory || processed != files.size() ||
        !equals_digest(zip_digest, assets["sha256"] | ""))
    {
        error = "The complete asset ZIP failed verification";
        return false;
    }
    return true;
}
