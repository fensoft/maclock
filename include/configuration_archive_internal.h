#pragma once
#include "configuration_archive.h"
#include <vector>

class TransferSlices;

namespace archive_detail
{
inline constexpr char kArchiveFormat[] =
    "maclock-configuration";
inline constexpr uint8_t kArchiveVersion = 3;
inline constexpr char kConfigurationEntry[] =
    "configuration.json";
inline constexpr char kDownloadedPrefix[] =
    "downloaded/";
inline constexpr char kFloppyPrefix[] =
    "floppies/";
inline constexpr char kLoadingPrefix[] =
    "loading/";
inline constexpr char kRomEntry[] =
    "rom/vMac.ROM";
inline constexpr char kRomPath[] =
    "/vMac.ROM";
inline constexpr char kRestoreRoot[] =
    "/.maclock-restore";
inline constexpr char kRestoreJournal[] =
    "/.maclock-restore/pending.json";
inline constexpr char kRestoreDraft[] =
    "/.maclock-restore/draft.json";
inline constexpr size_t kIoBufferSize = 1024;
inline constexpr size_t kMaxConfigurationBytes =
    64U * 1024U;
inline constexpr uint32_t kMaxArchiveEntryBytes =
    32U * 1024U * 1024U;
inline constexpr size_t kMaxArchiveEntries = 256;

enum RestorePart : uint8_t {
    Settings = 1, Sounds = 2, Faces = 4, Loading = 8,
    Photos = 16, Disks = 32, Rom = 64, AllParts = 127
};

struct ExportEntry
{
    String archive_name;
    String source_path;
    String content;
    uint32_t size = 0;
    uint32_t crc = 0;
    uint32_t local_offset = 0;
    bool memory = false;
};

bool calculate_file_crc(
    ExportEntry &entry, String &error, TransferSlices *slices = nullptr);

uint8_t restore_parts(WebServer &server);
uint8_t media_part(const String &name);
uint16_t read_u16(const uint8_t *data);
uint32_t read_u32(const uint8_t *data);
void write_u16(uint8_t *data, uint16_t value);
void write_u32(uint8_t *data, uint32_t value);
uint32_t crc32_update(
    uint32_t crc, const uint8_t *data, size_t length);
bool valid_relative_path(const char *path);
bool is_floppy_name(const char *name);
bool ensure_parent_directories(const char *path);
void collect_files(
    const char *path, std::vector<String> &files);
void remove_tree(const char *path);
void collect_root_floppies(
    std::vector<String> &files);
String transaction_file(const char *prefix, size_t index);
bool restore_file_target(const String &path, bool &exists);
String restore_destination(const String &name);
void serialize_configuration(
    const ControlPanelConfiguration &configuration,
    String &json);
bool deserialize_configuration(
    const String &json,
    ControlPanelConfiguration &configuration,
    String &error);
bool prepare_restore(const std::vector<String> &media,
                            const ControlPanelConfiguration &previous, bool settings);
bool install_media(const std::vector<String> &media);
bool rollback_restore(ControlPanelEventSink &events, bool restore_settings);
void resolve_restored_sounds(
    ControlPanelConfiguration &configuration,
    std::vector<String> &warnings);
void send_result(
    WebServer &server, bool ok, const char *message,
    const std::vector<String> &warnings,
    bool network_changed, int status);

} // namespace archive_detail
