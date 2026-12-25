#ifndef MACLOCK_LOCAL
#include "update_operations.h"
#include "asset_inventory.h"
#include "project_assets.h"
#include "update_journal.h"
#include <LittleFS.h>
#include <SHA2Builder.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>
#include <miniz.h>

namespace update_detail
{
class HashedStream
{
public:
    using ProgressCallback =
        void (*)(void *context, uint8_t progress);

    HashedStream(
        NetworkClient &client, size_t length,
        ProgressCallback progress_callback = nullptr,
        void *progress_context = nullptr)
        : client_(client), remaining_(length), total_(length),
          progress_callback_(progress_callback),
          progress_context_(progress_context)
    {
        hash_.begin();
    }

    bool readExact(uint8_t *destination, size_t length)
    {
        if (length > remaining_)
            return false;
        size_t read = 0;
        uint32_t idle_since = millis();
        while (read < length)
        {
            const int count = client_.read(
                destination + read, length - read);
            if (count > 0)
            {
                hash_.add(destination + read, count);
                read += static_cast<size_t>(count);
                remaining_ -= static_cast<size_t>(count);
                reportProgress();
                idle_since = millis();
                continue;
            }
            if (millis() - idle_since > kNetworkTimeoutMs)
                return false;
            vTaskDelay(pdMS_TO_TICKS(1));
        }
        return true;
    }

    bool discard(size_t length)
    {
        uint8_t buffer[1024];
        while (length)
        {
            const size_t count =
                min(length, sizeof(buffer));
            if (!readExact(buffer, count))
                return false;
            length -= count;
        }
        return true;
    }

    String finish()
    {
        hash_.calculate();
        return hash_.toString();
    }

    size_t remaining() const { return remaining_; }

private:
    void reportProgress()
    {
        if (!progress_callback_ || !total_)
            return;
        const uint8_t progress = static_cast<uint8_t>(
            min<size_t>(99, (total_ - remaining_) * 100 / total_));
        if (progress == last_progress_)
            return;
        last_progress_ = progress;
        progress_callback_(progress_context_, progress);
    }

    NetworkClient &client_;
    size_t remaining_;
    size_t total_;
    ProgressCallback progress_callback_;
    void *progress_context_;
    uint8_t last_progress_ = UINT8_MAX;
    SHA256Builder hash_;
};

__attribute__((noinline))
bool copy_stored_entry(
    HashedStream &stream, fs::File &file,
    size_t compressed_size, SHA256Builder &hash,
    size_t &written)
{
    uint8_t buffer[4096];
    written = 0;
    while (compressed_size)
    {
        const size_t count =
            min(compressed_size, sizeof(buffer));
        if (!stream.readExact(buffer, count))
            return false;
        if (file.write(buffer, count) != count)
            return false;
        hash.add(buffer, count);
        written += count;
        compressed_size -= count;
    }
    return true;
}

__attribute__((noinline))
bool inflate_entry(
    HashedStream &stream, fs::File &file,
    size_t compressed_size, SHA256Builder &hash,
    size_t &written, size_t limit)
{
    auto allocate_ota_buffer = [](size_t size) -> void *
    {
        void *buffer = heap_caps_malloc(
            size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        return buffer ? buffer : malloc(size);
    };
    auto *dictionary = static_cast<uint8_t *>(
        allocate_ota_buffer(TINFL_LZ_DICT_SIZE));
    auto *input = static_cast<uint8_t *>(
        allocate_ota_buffer(4096));
    auto *decompressor = static_cast<tinfl_decompressor *>(
        allocate_ota_buffer(sizeof(tinfl_decompressor)));
    if (!dictionary || !input || !decompressor)
    {
        free(decompressor);
        free(input);
        free(dictionary);
        return false;
    }
    const auto release_buffers = [&]()
    {
        free(decompressor);
        free(input);
        free(dictionary);
    };
    size_t input_offset = 0;
    size_t input_available = 0;
    size_t compressed_remaining = compressed_size;
    size_t output_offset = 0;
    written = 0;
    tinfl_init(decompressor);
    tinfl_status status = TINFL_STATUS_NEEDS_MORE_INPUT;

    while (status != TINFL_STATUS_DONE)
    {
        if (!input_available)
        {
            if (!compressed_remaining)
            {
                release_buffers();
                return false;
            }
            input_available =
                min(compressed_remaining, size_t(4096));
            if (!stream.readExact(input, input_available))
            {
                release_buffers();
                return false;
            }
            compressed_remaining -= input_available;
            input_offset = 0;
        }

        size_t consumed = input_available;
        size_t produced = TINFL_LZ_DICT_SIZE - output_offset;
        const mz_uint32 flags =
            compressed_remaining ? TINFL_FLAG_HAS_MORE_INPUT : 0;
        status = tinfl_decompress(
            decompressor, input + input_offset, &consumed,
            dictionary, dictionary + output_offset, &produced,
            flags);
        input_offset += consumed;
        input_available -= consumed;

        if (produced)
        {
            if (produced > limit - written || file.write(
                    dictionary + output_offset, produced) !=
                produced)
            {
                release_buffers();
                return false;
            }
            hash.add(dictionary + output_offset, produced);
            written += produced;
            output_offset += produced;
            if (output_offset == TINFL_LZ_DICT_SIZE)
                output_offset = 0;
        }

        if (status < TINFL_STATUS_DONE ||
            (status == TINFL_STATUS_NEEDS_MORE_INPUT &&
             !input_available && !compressed_remaining))
        {
            release_buffers();
            return false;
        }
    }

    const bool exact =
        !input_available && !compressed_remaining;
    release_buffers();
    return exact;
}
#include "update_stream.h"
static bool load_stock(Preferences &prefs, StockInventory &stock)
{
    if (!LittleFS.exists(kStockFile))
    {
        // A lost receipt is not a legacy installation. In that case adopt
        // identical bytes and repair missing assets without guessing ownership.
        if (prefs.getString("stockHash", "").length()) return true;
        for (const auto &asset : kBundledAssets)
            if (asset.path) stock.entries.push_back(asset);
        return true;
    }
    if (!matches_stock(kStockFile, prefs.getString("stockHash", ""))) return false;
    auto file = LittleFS.open(kStockFile, "r");
    if (!file || file.isDirectory() || file.size() > StockInventory::max_bytes)
        return false;
    stock.bytes.resize(file.size());
    return stock.bytes.size() >= StockInventory::header_size &&
           file.read(stock.bytes.data(), stock.bytes.size()) == stock.bytes.size() &&
           stock.parse(valid_asset_path);
}

static bool stage_stock(Preferences &prefs, StockInventory &stock)
{
    auto file = LittleFS.open(kStagedStock, "w");
    if (!file || file.write(stock.bytes.data(), stock.bytes.size()) != stock.bytes.size())
        return false;
    file.close();
    SHA256Builder hash;
    hash.begin();
    hash.add(stock.bytes.data(), stock.bytes.size());
    hash.calculate();
    const String expected = hash.toString();
    return matches_stock(kStagedStock, expected) &&
           prefs.putString("otaOwners", expected) == expected.length();
}

static AssetAction plan_asset(const char *path, const char *incoming,
                              const std::vector<ProjectAsset> &previous)
{
    String digest;
    if (!LittleFS.exists(path))
        return AssetAction::Add;
    if (!hash_file(path, digest))
    {
        Serial.printf("Preserving unreadable asset: %s\n", path);
        return AssetAction::Conflict;
    }
    if (equals_digest(digest, incoming))
        return AssetAction::Keep;
    const auto action = assetAction(path, digest.c_str(), incoming, previous);
    if (action == AssetAction::Conflict)
        Serial.printf("Preserving local asset: %s\n", path);
    return action;
}

bool install_assets(
    UpdateService::State &state, ManifestIndex &manifest_index,
    JsonObjectConst assets, const String &assets_url,
    String &error, const String &payload, const char *target, bool refresh)
{
    AssetBudget budget;
    budget.directory(); // /.ota
    std::vector<String> directories;
    uint16_t changed_before_download = 0;
    // The update network guard excludes panel uploads for this operation.
    // Reuse only the live-tree decision, never the incoming or boot digest.
    StockInventory previous;
    if (!load_stock(*state.preferences, previous))
    {
        error = "Cannot verify the installed asset inventory; no files changed";
        return false;
    }
    for (auto &entry : manifest_index)
        entry.action = plan_asset(entry.path, entry.file["sha256"] | "", previous.entries);
    std::vector<const ProjectAsset *> obsolete;
    const size_t conflicts = planProjectChanges(manifest_index, previous.entries, refresh,
        [&](const char *path) { return find_manifest_file(manifest_index, path); },
        [](const ProjectAsset &asset) {
            if (!valid_asset_path(asset.path) || !LittleFS.exists(asset.path))
                return PreviousImage::Missing;
            String digest;
            if (hash_file(asset.path, digest) && equals_digest(digest, asset.digest))
                return PreviousImage::Original;
            Serial.printf("Preserving locally edited image and project: %s\n", asset.path);
            return PreviousImage::Modified;
        }, obsolete);
    for (size_t i = 0; i < obsolete.size(); ++i)
        budget.add(0, sizeof(AssetRecord));
    StockInventory next;
    for (const auto &entry : manifest_index)
    {
        const char *path = entry.path;
        JsonObjectConst file = entry.file;
        next.append(path, file["sha256"].as<const char *>(), entry.action);
        if (writesAsset(entry.action))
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
    if (next.bytes.size() > StockInventory::max_bytes)
    {
        error = "Asset inventory exceeds the metadata limit";
        return false;
    }
    budget.add(next.bytes.size(), 0);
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
    state.snapshot.project_conflicts = static_cast<uint16_t>(conflicts);
    portEXIT_CRITICAL(&state.mux);

    if (!begin_batch(*state.preferences, refresh, target, payload, error))
        return false;
    if (!stage_stock(*state.preferences, next))
    {
        error = "Cannot verify staged asset inventory";
        return false;
    }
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
    VerifiedNetworkClient client;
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
    uint16_t changed = 0;
    const auto stage = [&](const String &path, const ManifestEntry &entry, uint16_t method,
                           uint32_t compressed_size, uint32_t uncompressed_size)
    {
        if (!writesAsset(entry.action))
        {
            if (!input.discard(compressed_size))
            {
                error = "An unchanged ZIP entry was truncated";
                return false;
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
                return false;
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
                          hash, written, uncompressed_size);
            output.close();
            hash.calculate();
            const String digest = hash.toString();
            if (!copied || written != uncompressed_size ||
                !equals_digest(digest, entry.file["sha256"] | ""))
            {
                error =
                    "An asset failed decompression or verification";
                return false;
            }
            AssetRecord record = {};
            strlcpy(record.path, path.c_str(), sizeof(record.path));
            strlcpy(record.digest, digest.c_str(), sizeof(record.digest));
            record.existed = LittleFS.exists(record.path);
            if (index.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record)) != sizeof(record))
            {
                error = "Cannot write asset index";
                return false;
            }
        }

        return true;
    };
    const bool verified = verify_asset_stream(input, assets, manifest_index, error, stage);
    http.end();
    if (!verified) return false;

    // Append only after the incoming archive has verified, so staged file
    // ordinals are unchanged. Retirements never count as free staging space.
    for (const auto *asset : obsolete)
    {
        AssetRecord record = {};
        strlcpy(record.path, asset->path, sizeof(record.path));
        strlcpy(record.digest, asset->digest, sizeof(record.digest));
        record.existed = kRetire;
        if (index.write(reinterpret_cast<const uint8_t *>(&record), sizeof(record)) != sizeof(record))
        {
            error = "Cannot journal obsolete project image";
            return false;
        }
    }
    index.close();
    fs::File check = LittleFS.open(kBatchIndex);
    if (!check || check.size() != (changed + obsolete.size()) * sizeof(AssetRecord) ||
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

} // namespace update_detail
#endif
