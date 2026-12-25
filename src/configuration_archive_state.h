#pragma once
#include "configuration_archive_internal.h"
#include "archive_upload.h"
#include "asset_health.h"
#include <LittleFS.h>

namespace archive_detail
{
class RestoreParser
{
public:
    bool begin(uint8_t parts, bool preview);

    bool feed(const uint8_t *data, size_t length);

    bool finish();

    void abort();

    const String &configuration() const
    {
        return configuration_;
    }

    const String &error() const
    {
        return error_;
    }

    bool preview() const { return preview_; }
    size_t available() const { return available_; }
    uint64_t required() const { return budget_.peak(); }
    bool selected(uint8_t part) const { return (parts_ & part) != 0; }
    bool settingsSelected() const { return selected(Settings); }

    const std::vector<String> &media() const { return media_; }

private:
    enum class ParserState : uint8_t
    {
        Signature,
        Header,
        Name,
        Extra,
        Data,
        Trailing,
        Failed
    };

    void fail(const char *message);

    bool start_header();

    bool duplicate_name() const;

    bool check_capacity();

    bool include_media(const String &path);

    bool check_project();

    bool open_entry();

    bool finish_entry();

    void push_tail(uint8_t byte);

    ParserState state_ = ParserState::Failed;
    fs::File output_;
    bool project_entry_ = false;
    String project_json_;
    std::vector<String> missing_assets_;
    String configuration_;
    String error_;
    String name_;
    std::vector<String> names_;
    uint8_t field_[26] = {};
    size_t field_length_ = 0;
    uint8_t tail_[22] = {};
    size_t tail_length_ = 0;
    uint32_t stream_offset_ = 0;
    uint32_t record_offset_ = 0;
    uint32_t central_offset_ = 0;
    uint32_t expected_crc_ = 0;
    uint32_t current_crc_ = 0;
    uint32_t data_remaining_ = 0;
    uint32_t entry_size_ = 0;
    uint16_t name_remaining_ = 0;
    uint16_t extra_remaining_ = 0;
    uint16_t entry_count_ = 0;
    bool current_is_configuration_ = false;
    bool preview_ = false;
    AssetBudget budget_;
    size_t available_ = 0;
    std::vector<String> missing_parents_;
    uint8_t parts_ = 0;
    bool stage_entry_ = false;
    bool configuration_seen_ = false;
    std::vector<String> media_;
};

} // namespace archive_detail

struct ConfigurationArchive::State
{
    ControlPanelEventSink *events = nullptr;
    ArchiveUpload<ControlPanelEventSink, archive_detail::RestoreParser> upload;
    bool blocked_by_update = false;
};
