#ifdef MACLOCK_CONFIGURATION_ARCHIVE_COMBINED_SOURCE
class RestoreParser
{
public:
    bool begin(uint8_t parts, bool preview)
    {
        preview_ = preview;
        if (!parts)
        {
            fail("Choose at least one valid backup category");
            return false;
        }
        parts_ = parts;
        if (LittleFS.exists(kRestoreJournal))
        {
            fail("A previous restore needs recovery");
            return false;
        }
        abort();
        // Take a fresh snapshot for each request, before creating our own
        // staging directory. A preview is not a reservation.
        const size_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
        available_ = total > used ? total - used : 0;
        budget_ = AssetBudget{};
        budget_.directory();
        budget_.journal = 8192; // settings snapshot and JSON framing
        if (!preview_ && !check_capacity())
            return false;
        if (!preview_ && (LittleFS.exists(kRestoreRoot) || !LittleFS.mkdir(kRestoreRoot)))
        {
            fail("Could not create restore staging folders");
            return false;
        }
        state_ = ParserState::Signature;
        return true;
    }

    bool feed(const uint8_t *data, size_t length)
    {
        if (!data || state_ == ParserState::Failed)
            return false;
        while (length && state_ != ParserState::Failed)
        {
            if (state_ == ParserState::Trailing)
            {
                for (size_t index = 0; index < length; ++index)
                    push_tail(data[index]);
                stream_offset_ += length;
                return true;
            }
            if (state_ == ParserState::Data)
            {
                const size_t count =
                    std::min<size_t>(
                        length, data_remaining_);
                if (output_ &&
                    output_.write(data, count) != count)
                {
                    fail("Could not write a restored file");
                    return false;
                }
                if (project_entry_)
                {
                    for (size_t i = 0; i < count; ++i)
                        project_json_ += static_cast<char>(data[i]);
                }
                if (current_is_configuration_)
                {
                    for (size_t index = 0;
                         index < count; ++index)
                    {
                        configuration_ +=
                            static_cast<char>(data[index]);
                    }
                }
                current_crc_ =
                    crc32_update(current_crc_, data, count);
                data += count;
                length -= count;
                stream_offset_ += count;
                data_remaining_ -= count;
                if (!data_remaining_ && !finish_entry())
                    return false;
                continue;
            }

            const uint8_t byte = *data++;
            --length;
            ++stream_offset_;
            if (state_ == ParserState::Signature)
            {
                field_[field_length_++] = byte;
                if (field_length_ != 4)
                    continue;
                const uint32_t signature =
                    read_u32(field_);
                field_length_ = 0;
                if (signature == 0x04034B50UL)
                {
                    record_offset_ = stream_offset_ - 4;
                    state_ = ParserState::Header;
                }
                else if (signature == 0x02014B50UL)
                {
                    central_offset_ = stream_offset_ - 4;
                    state_ = ParserState::Trailing;
                    push_tail(0x50);
                    push_tail(0x4B);
                    push_tail(0x01);
                    push_tail(0x02);
                }
                else
                {
                    fail("The ZIP archive has an invalid record");
                }
                continue;
            }
            if (state_ == ParserState::Header)
            {
                field_[field_length_++] = byte;
                if (field_length_ == 26)
                {
                    if (!start_header())
                        return false;
                }
                continue;
            }
            if (state_ == ParserState::Name)
            {
                name_ += static_cast<char>(byte);
                if (--name_remaining_ == 0)
                {
                    state_ = extra_remaining_
                                 ? ParserState::Extra
                                 : ParserState::Data;
                    if (!extra_remaining_ &&
                        !open_entry())
                    {
                        return false;
                    }
                }
                continue;
            }
            if (state_ == ParserState::Extra)
            {
                if (--extra_remaining_ == 0)
                {
                    state_ = ParserState::Data;
                    if (!open_entry())
                        return false;
                }
            }
        }
        return state_ != ParserState::Failed;
    }

    bool finish()
    {
        if (output_)
            output_.close();
        if (state_ != ParserState::Trailing ||
            tail_length_ != sizeof(tail_) ||
            read_u32(tail_) != 0x06054B50UL ||
            read_u16(tail_ + 4) != 0 ||
            read_u16(tail_ + 6) != 0 ||
            read_u16(tail_ + 8) != entry_count_ ||
            read_u16(tail_ + 10) != entry_count_ ||
            read_u32(tail_ + 16) != central_offset_ ||
            read_u16(tail_ + 20) != 0 ||
            static_cast<uint64_t>(
                read_u32(tail_ + 12)) +
                    central_offset_ + sizeof(tail_) !=
                stream_offset_ ||
            !configuration_seen_)
        {
            fail("The ZIP archive is incomplete or invalid");
            return false;
        }
        // Manifests may precede their images. Only unresolved paths survive
        // between entries, never the images or a collection of JSON documents.
        for (const auto &path : missing_assets_)
        {
            if (std::find(media_.begin(), media_.end(), path) == media_.end())
            {
                fail("A project image is missing from this backup and Maclock");
                return false;
            }
        }
        return true;
    }

    void abort()
    {
        if (output_)
            output_.close();
        if (!preview_ && !LittleFS.exists(kRestoreJournal))
            remove_tree(kRestoreRoot);
        state_ = ParserState::Failed;
        error_.clear();
        configuration_.clear();
        names_.clear();
        field_length_ = 0;
        tail_length_ = 0;
        stream_offset_ = 0;
        central_offset_ = 0;
        entry_count_ = 0;
        configuration_seen_ = false;
        media_.clear();
        missing_parents_.clear();
        missing_assets_.clear();
        project_json_.clear();
        project_entry_ = false;
    }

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

    void fail(const char *message)
    {
        if (output_)
            output_.close();
        error_ = message;
        state_ = ParserState::Failed;
    }

    bool start_header()
    {
        const uint16_t flags = read_u16(field_ + 2);
        const uint16_t method = read_u16(field_ + 4);
        expected_crc_ = read_u32(field_ + 10);
        const uint32_t compressed_size =
            read_u32(field_ + 14);
        data_remaining_ = read_u32(field_ + 18);
        entry_size_ = data_remaining_;
        name_remaining_ = read_u16(field_ + 22);
        extra_remaining_ = read_u16(field_ + 24);
        field_length_ = 0;
        if ((flags & ~0x0800U) != 0 ||
            method != 0 ||
            compressed_size != data_remaining_ ||
            data_remaining_ > kMaxArchiveEntryBytes ||
            name_remaining_ == 0 ||
            name_remaining_ >= 160 ||
            extra_remaining_ > 1024 ||
            entry_count_ >= kMaxArchiveEntries)
        {
            fail("The ZIP archive uses unsupported features");
            return false;
        }
        name_.clear();
        name_.reserve(name_remaining_);
        state_ = ParserState::Name;
        return true;
    }

    bool duplicate_name() const
    {
        for (const String &existing : names_)
        {
            if (existing == name_)
                return true;
        }
        return false;
    }

    bool check_capacity()
    {
        if (required() <= available_)
            return true;
        fail("Not enough free space to safely restore this selection");
        return false;
    }

    bool include_media(const String &path)
    {
        bool existed = false;
        if (!restore_file_target(path, existed))
            return false;
        budget_.add(entry_size_, 64 + 2 * path.length());
        if (existed)
            return true;
        // An earlier entry may have reserved this path as a directory.
        if (std::find(missing_parents_.begin(), missing_parents_.end(), path) != missing_parents_.end())
            return false;
        for (const char *slash = strchr(path.c_str() + 1, '/'); slash; slash = strchr(slash + 1, '/'))
        {
            const String parent = path.substring(0, slash - path.c_str());
            if (std::find(missing_parents_.begin(), missing_parents_.end(), parent) != missing_parents_.end())
                continue;
            if (LittleFS.exists(parent.c_str()))
            {
                auto directory = LittleFS.open(parent.c_str(), "r");
                if (!directory || !directory.isDirectory())
                    return false;
                continue;
            }
            // Conversely, a preceding entry may already supply a file
            // where the current entry needs a new directory.
            if (std::find(media_.begin(), media_.end(), parent.substring(1)) != media_.end())
                return false;
            missing_parents_.push_back(parent);
            budget_.directory();
        }
        return true;
    }

    bool check_project()
    {
        const bool loading = name_.startsWith(kLoadingPrefix);
        JsonDocument project;
        if (project_json_.length() != entry_size_ ||
            deserializeJson(project, project_json_.c_str(), entry_size_) ||
            !ProjectContract::valid(project, loading, entry_size_))
            return false;
        const String prefix = name_.substring(0, name_.lastIndexOf("/") + 1);
        return ProjectContract::hasAssets(project, [&](const char *asset) {
            const String path = prefix + asset;
            if (std::find(media_.begin(), media_.end(), path) != media_.end() ||
                std::find(missing_assets_.begin(), missing_assets_.end(), path) != missing_assets_.end())
                return true;
            auto file = LittleFS.open((String("/") + path).c_str(), "r");
            if (file && !file.isDirectory() && file.size())
                return true;
            // Each unresolved path needs its own ZIP entry.
            if (missing_assets_.size() >= kMaxArchiveEntries)
                return false;
            missing_assets_.push_back(path);
            return true;
        });
    }

    bool open_entry()
    {
        if (duplicate_name())
        {
            fail("The ZIP archive contains duplicate files");
            return false;
        }
        names_.push_back(name_);
        current_crc_ = 0xFFFFFFFFUL;
        current_is_configuration_ = false;
        stage_entry_ = false;
        if (name_ == kConfigurationEntry)
        {
            if (configuration_seen_ ||
                data_remaining_ > kMaxConfigurationBytes)
            {
                fail("configuration.json is invalid");
                return false;
            }
            configuration_seen_ = true;
            current_is_configuration_ = true;
            configuration_.clear();
            configuration_.reserve(data_remaining_);
        }
        else
        {
            const String destination = restore_destination(name_);
            if (!destination.length())
            {
                fail("The backup contains an invalid media path");
                return false;
            }
            // Parse and CRC every entry, but never allocate space for excluded media.
            if (!(parts_ & media_part(name_)))
                return data_remaining_ ? true : finish_entry();
            const bool loading = name_.startsWith(kLoadingPrefix);
            if (loading || name_.startsWith("clockface/"))
            {
                const char *leaf = strrchr(name_.c_str(), '/');
                project_entry_ = !strcmp(leaf, loading ? "/loading.json" : "/clockface.json");
                // An incoming empty image must not pass by resolving to the
                // previous non-empty file which it would replace.
                const char *ext = strrchr(leaf, '.');
                if (!entry_size_ && ext && !strcasecmp(ext, ".png"))
                {
                    fail("Empty project image in backup");
                    return false;
                }
                if (project_entry_)
                {
                    if (!entry_size_ || entry_size_ > ProjectContract::MaxBytes)
                    {
                        fail("Invalid project size in backup");
                        return false;
                    }
                    project_json_.reserve(entry_size_);
                }
            }
            if (!include_media(destination))
            {
                fail("A backup file conflicts with a directory");
                return false;
            }
            if (preview_)
            {
                media_.push_back(name_);
                return data_remaining_ ? true : finish_entry();
            }
            if (!check_capacity())
                return false;
            stage_entry_ = true;
            const String path = transaction_file("new", media_.size());
            output_ = LittleFS.open(path.c_str(), "w");
            if (!output_)
            {
                fail("Could not stage a restored file");
                return false;
            }
            media_.push_back(name_);
        }
        return data_remaining_ ? true : finish_entry();
    }

    bool finish_entry()
    {
        if (output_)
            output_.close();
        const uint32_t actual_crc =
            current_crc_ ^ 0xFFFFFFFFUL;
        if (actual_crc != expected_crc_)
        {
            fail("A ZIP entry failed its CRC check");
            return false;
        }
        // A buffered filesystem may report a successful write before it
        // runs out of space at close. Verify what was actually persisted.
        if (stage_entry_)
        {
            ExportEntry staged;
            staged.source_path = transaction_file("new", media_.size() - 1);
            if (!calculate_file_crc(staged, error_) ||
                staged.size != entry_size_ || staged.crc != expected_crc_)
            {
                fail("Could not verify staged backup media");
                return false;
            }
        }
        if (project_entry_)
        {
            if (!check_project())
            {
                fail("Invalid project in backup");
                return false;
            }
            project_json_.clear();
            project_entry_ = false;
        }
        ++entry_count_;
        current_is_configuration_ = false;
        state_ = ParserState::Signature;
        return true;
    }

    void push_tail(uint8_t byte)
    {
        if (tail_length_ < sizeof(tail_))
        {
            tail_[tail_length_++] = byte;
            return;
        }
        memmove(tail_, tail_ + 1, sizeof(tail_) - 1);
        tail_[sizeof(tail_) - 1] = byte;
    }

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
#endif
