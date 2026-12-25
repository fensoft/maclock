#include "configuration_archive_internal.h"
#include <LittleFS.h>
#include <strings.h>
#include <algorithm>
#include "transfer_slices.h"
#include "runtime_metrics.h"

namespace archive_detail
{
uint8_t restore_parts(WebServer &server)
{
    if (!server.hasArg("parts")) return AllParts; // v2/v3 clients
    const String raw = server.arg("parts");
    if (!raw.length() || raw.length() > 3) return 0;
    unsigned value = 0;
    for (char c : raw)
    {
        if (c < '0' || c > '9') return 0;
        value = value * 10 + c - '0';
    }
    return value <= AllParts ? value : 0;
}

uint8_t media_part(const String &name)
{
    if (name.startsWith(kDownloadedPrefix)) return Sounds;
    if (name.startsWith(kFloppyPrefix)) return Disks;
    if (name.startsWith(kLoadingPrefix)) return Loading;
    if (name.startsWith("clockface/")) return Faces;
    if (name.startsWith("screensaver/")) return Photos;
    return name == kRomEntry ? Rom : 0;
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

void write_u16(uint8_t *data, uint16_t value)
{
    data[0] = static_cast<uint8_t>(value);
    data[1] = static_cast<uint8_t>(value >> 8);
}

void write_u32(uint8_t *data, uint32_t value)
{
    data[0] = static_cast<uint8_t>(value);
    data[1] = static_cast<uint8_t>(value >> 8);
    data[2] = static_cast<uint8_t>(value >> 16);
    data[3] = static_cast<uint8_t>(value >> 24);
}

uint32_t crc32_update(
    uint32_t crc, const uint8_t *data, size_t length)
{
    while (length--)
    {
        crc ^= *data++;
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^
                  (0xEDB88320UL &
                   static_cast<uint32_t>(
                       -static_cast<int32_t>(crc & 1)));
    }
    return crc;
}

bool valid_relative_path(const char *path)
{
    if (!path || !path[0] || path[0] == '/' || path[0] == '.' ||
        strstr(path, "//") || strstr(path, "/.") || path[strlen(path) - 1] == '/' ||
        strchr(path, '\\') || strstr(path, "..") ||
        strlen(path) >= 160)
    {
        return false;
    }
    for (const char *cursor = path; *cursor; ++cursor)
    {
        const unsigned char value =
            static_cast<unsigned char>(*cursor);
        if (value < 0x20 || value == 0x7F)
            return false;
    }
    return true;
}

bool is_floppy_name(const char *name)
{
    return name && strlen(name) == 9 &&
           strncasecmp(name, "disk", 4) == 0 &&
           name[4] >= '1' && name[4] <= '9' &&
           strcasecmp(name + 5, ".dsk") == 0;
}

bool ensure_parent_directories(const char *path)
{
    if (!path || path[0] != '/' || strstr(path, ".."))
        return false;
    char directory[192] = {};
    strlcpy(directory, path, sizeof(directory));
    for (char *cursor = directory + 1; *cursor; ++cursor)
    {
        if (*cursor != '/')
            continue;
        *cursor = '\0';
        if (LittleFS.exists(directory))
        {
            File parent = LittleFS.open(directory, "r");
            if (!parent || !parent.isDirectory())
                return false;
        }
        else if (!LittleFS.mkdir(directory))
        {
            return false;
        }
        *cursor = '/';
    }
    return true;
}

bool calculate_file_crc(
    ExportEntry &entry, String &error, TransferSlices *slices)
{
    runtime_metrics::Scope profile(runtime_metrics::Metric::ArchiveCrc);
    fs::File file =
        LittleFS.open(entry.source_path.c_str(), "r");
    if (!file || file.isDirectory() ||
        file.size() > UINT32_MAX)
    {
        file.close();
        error = String("Could not read ") +
                entry.source_path;
        return false;
    }
    entry.size = static_cast<uint32_t>(file.size());
    uint8_t buffer[kIoBufferSize];
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t remaining = entry.size;
    while (remaining)
    {
        const size_t requested =
            std::min<size_t>(
                sizeof(buffer), remaining);
        const size_t count =
            file.read(buffer, requested);
        if (count == 0)
        {
            file.close();
            error = String("Could not read ") +
                    entry.source_path;
            return false;
        }
        if (slices && !slices->checkpoint())
        {
            error = "Backup client disconnected";
            return false;
        }
        crc = crc32_update(crc, buffer, count);
        remaining -= count;
    }
    file.close();
    entry.crc = crc ^ 0xFFFFFFFFUL;
    return true;
}

} // namespace archive_detail
