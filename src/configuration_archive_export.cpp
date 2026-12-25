#include "configuration_archive_state.h"
#include "transfer_slices.h"
#include "runtime_metrics.h"
#include <algorithm>
#include <time.h>
#ifdef MACLOCK_LOCAL
#include "host_compat.h"
#endif

using namespace archive_detail;

namespace
{
static bool build_export_entries(
    ControlPanelEventSink &events, TransferSlices &slices,
    std::vector<ExportEntry> &entries,
    String &error)
{
    ExportEntry configuration;
    configuration.archive_name = kConfigurationEntry;
    configuration.memory = true;
    serialize_configuration(
        events.controlPanelConfiguration(),
        configuration.content);
    configuration.size =
        static_cast<uint32_t>(
            configuration.content.length());
    configuration.crc =
        crc32_update(
            0xFFFFFFFFUL,
            reinterpret_cast<const uint8_t *>(
                configuration.content.c_str()),
            configuration.content.length()) ^
        0xFFFFFFFFUL;
    entries.push_back(configuration);

    // Keep project-local assets alongside the JSON and selected project ID.
    for (const char *root : {"/downloaded", "/loading", "/clockface", "/screensaver"})
    {
        std::vector<String> files;
        collect_files(root, files);
        for (const String &path : files)
        {
            ExportEntry entry;
            entry.source_path = path;
            entry.archive_name = path.substring(1);
            if (restore_destination(entry.archive_name) != path)
            {
                error = String("Unsupported backup path: ") + path;
                return false;
            }
            if (!calculate_file_crc(entry, error, &slices))
                return false;
            entries.push_back(entry);
        }
    }

    std::vector<String> floppies;
    collect_root_floppies(floppies);
    for (const String &path : floppies)
    {
        ExportEntry entry;
        entry.source_path = path;
        const char *name =
            strrchr(path.c_str(), '/');
        entry.archive_name =
            String(kFloppyPrefix) +
            (name ? name + 1 : path.c_str());
        if (!calculate_file_crc(entry, error, &slices))
            return false;
        entries.push_back(entry);
    }

    if (LittleFS.exists(kRomPath))
    {
        ExportEntry entry;
        entry.source_path = kRomPath;
        entry.archive_name = kRomEntry;
        if (!calculate_file_crc(entry, error, &slices))
            return false;
        entries.push_back(entry);
    }

    if (entries.size() > kMaxArchiveEntries)
    {
        error = "Too many files to back up";
        return false;
    }
    return true;
}

static bool stream_zip(
    TransferSlices &slices, std::vector<ExportEntry> &entries)
{
    runtime_metrics::Scope profile(runtime_metrics::Metric::ArchiveStream);
    uint32_t offset = 0;
    auto write = [&](const uint8_t *data, size_t size) {
        if (!slices.sendData(data, size)) return false;
        offset += size;
        return true;
    };
    uint8_t header[46] = {};
    uint8_t buffer[kIoBufferSize];

    for (ExportEntry &entry : entries)
    {
        entry.local_offset = offset;
        memset(header, 0, 30);
        write_u32(header, 0x04034B50UL);
        write_u16(header + 4, 20);
        write_u16(header + 6, 0x0800);
        write_u16(header + 8, 0);
        write_u32(header + 14, entry.crc);
        write_u32(header + 18, entry.size);
        write_u32(header + 22, entry.size);
        write_u16(
            header + 26,
            static_cast<uint16_t>(
                entry.archive_name.length()));
        if (!write(header, 30)) return false;
        if (!write(reinterpret_cast<const uint8_t *>(
                entry.archive_name.c_str()),
            entry.archive_name.length())) return false;

        if (entry.memory)
        {
            if (!write(reinterpret_cast<const uint8_t *>(
                    entry.content.c_str()),
                entry.content.length())) return false;
            continue;
        }

        fs::File file =
            LittleFS.open(entry.source_path.c_str(), "r");
        uint32_t remaining = entry.size;
        while (file && remaining)
        {
            const size_t count = file.read(
                buffer,
                std::min<size_t>(
                    sizeof(buffer), remaining));
            if (!count)
                return false;
            if (!write(buffer, count)) return false;
            remaining -= count;
        }
        file.close();
        if (remaining) return false;
    }

    const uint32_t central_offset = offset;
    for (const ExportEntry &entry : entries)
    {
        memset(header, 0, sizeof(header));
        write_u32(header, 0x02014B50UL);
        write_u16(header + 4, 20);
        write_u16(header + 6, 20);
        write_u16(header + 8, 0x0800);
        write_u16(header + 10, 0);
        write_u32(header + 16, entry.crc);
        write_u32(header + 20, entry.size);
        write_u32(header + 24, entry.size);
        write_u16(
            header + 28,
            static_cast<uint16_t>(
                entry.archive_name.length()));
        write_u32(header + 42, entry.local_offset);
        if (!write(header, sizeof(header))) return false;
        if (!write(reinterpret_cast<const uint8_t *>(
                entry.archive_name.c_str()),
            entry.archive_name.length())) return false;
    }

    const uint32_t central_size = offset - central_offset;
    uint8_t end[22] = {};
    write_u32(end, 0x06054B50UL);
    write_u16(
        end + 8,
        static_cast<uint16_t>(entries.size()));
    write_u16(
        end + 10,
        static_cast<uint16_t>(entries.size()));
    write_u32(end + 12, central_size);
    write_u32(end + 16, central_offset);
    return write(end, sizeof(end));
}
} // namespace

void ConfigurationArchive::sendExport(WebServer &server)
{
    if (!state_ || !state_->events)
    {
        std::vector<String> warnings;
        send_result(
            server, false,
            "Control service is unavailable",
            warnings, false, 503);
        return;
    }

    if (!state_->events->beginControlPanelNetworkTransfer())
    {
        std::vector<String> warnings;
        send_result(server, false, "Transfer busy - try again", warnings, false, 503);
        return;
    }
    TransferSlices slices(server, *state_->events);
    std::vector<ExportEntry> entries;
    String error;
    if (!build_export_entries(
            *state_->events, slices, entries, error))
    {
        state_->events->endControlPanelNetworkTransfer();
        std::vector<String> warnings;
        send_result(
            server, false, error.c_str(),
            warnings, false, 500);
        return;
    }

    char timestamp[24] = {};
    const time_t now = time(nullptr);
    struct tm local_time = {};
#ifdef MACLOCK_LOCAL
    if (maclock_localtime(now, local_time))
#else
    if (localtime_r(&now, &local_time))
#endif
    {
        strftime(
            timestamp, sizeof(timestamp),
            "%Y-%m-%d_%H-%M-%S", &local_time);
    }
    const String filename =
        String("attachment; filename=\"maclock-backup-") +
        (timestamp[0] ? timestamp : "unknown-time") +
        ".zip\"";

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "Content-Disposition", filename);
    // Stored ZIP32: one local header, central header and two names per file.
    uint64_t length = 22;
    for (const auto &entry : entries)
        length += 76ULL + 2 * entry.archive_name.length() + entry.size;
    if (length >= UINT32_MAX)
    {
        state_->events->endControlPanelNetworkTransfer();
        server.send(500, "text/plain", "Backup exceeds ZIP32 limit");
        return;
    }
    server.setContentLength(static_cast<size_t>(length));
    server.send(200, "application/zip", "");
    if (!stream_zip(slices, entries))
    {
#ifndef MACLOCK_LOCAL
        server.client().stop(); // never mark a truncated ZIP complete
#endif
    }
    state_->events->endControlPanelNetworkTransfer();
}
