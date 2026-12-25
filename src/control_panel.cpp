#include "runtime_metrics.h"
#include "control_panel_upload.h"

#include <lvgl.h>
#include "src/draw/lv_image_decoder_private.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include <cstdio>
#include <cstring>

namespace
{
constexpr size_t kMaxUploadBytes = 1024U * 1024U;

bool image_size_allowed(uint32_t width, uint32_t height)
{
    // At most 1 MiB per decoded RGBA buffer. Keep the row stride bounded too.
    return width && width <= 2048 && height && height <= 2048 &&
           width * height <= kMaxUploadBytes / 4;
}

uint32_t read_be32(const uint8_t *p)
{
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) |
           (uint32_t(p[2]) << 8) | p[3];
}

bool valid_signature(File &file, ControlPanelUpload::Type type)
{
    uint8_t header[24];
    if (file.read(header, sizeof(header)) != sizeof(header))
        return false;
    if (type == ControlPanelUpload::Type::Png)
    {
        // Check full-width IHDR fields before LVGL narrows them to 16 bits.
        return !memcmp(header, "\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16) &&
               image_size_allowed(read_be32(header + 16), read_be32(header + 20));
    }
    uint8_t tail[2];
    return !memcmp(header, "\xff\xd8\xff", 3) && file.seek(file.size() - 2) &&
           file.read(tail, 2) == 2 && tail[0] == 0xff && tail[1] == 0xd9;
}

bool decodes(const String &path)
{
    runtime_metrics::Scope profile(runtime_metrics::Metric::Image);
    const String source = String("S:") + path;
    lv_image_decoder_dsc_t dsc{};
    lv_image_decoder_args_t args{};
    args.no_cache = true;
    if (lv_image_decoder_open(&dsc, source.c_str(), &args) != LV_RESULT_OK)
        return false;
    bool valid = image_size_allowed(dsc.header.w, dsc.header.h);
    if (valid && !dsc.decoded)
    {
        // TJpgDec decodes a block at a time; opening it only checked the header.
        const lv_area_t full{0, 0, dsc.header.w - 1, dsc.header.h - 1};
        lv_area_t area{LV_COORD_MIN, LV_COORD_MIN, LV_COORD_MIN, LV_COORD_MIN};
        do
        {
            valid = lv_image_decoder_get_area(&dsc, &full, &area) == LV_RESULT_OK;
        } while (valid && (area.x2 < full.x2 || area.y2 < full.y2));
    }
    lv_image_decoder_close(&dsc);
    return valid;
}
} // namespace

void ControlPanelUpload::reset()
{
    if (file_) file_.close();
    if (temporary_.length()) LittleFS.remove(temporary_.c_str());
    target_.clear();
    temporary_.clear();
    error_ = nullptr;
    written_ = 0;
    ended_ = false;
}

void ControlPanelUpload::fail(const char *error)
{
    reset();
    error_ = error;
}

void ControlPanelUpload::begin(const String &target, Type type)
{
    reset();
    if (!target.length())
        return fail("Invalid upload name");
    target_ = target;
    type_ = type;
    const char *ext = type == Type::Jpeg ? "jpg" : type == Type::Png ? "png" :
                      type == Type::Json ? "json" : "bin";
    // Never truncate an unrelated file, even if it has a staging filename.
    for (unsigned i = 0; i < 16; ++i)
    {
        char candidate[40];
        snprintf(candidate, sizeof(candidate), "/.maclock-upload-%u.%s", i, ext);
        if (LittleFS.exists(candidate)) continue;
        temporary_ = candidate;
        file_ = LittleFS.open(candidate, "w");
        if (file_) return;
        break;
    }
    fail("Could not stage upload");
}

void ControlPanelUpload::append(const uint8_t *bytes, size_t count)
{
    if (!file_ || ended_ || !count) return;
    if (type_ == Type::Rom && count > 128U * 1024U - written_)
        return fail("The Macintosh Plus ROM must be exactly 128 KiB");
    if (type_ == Type::Mp3 && count > maxSoundBytes - written_)
        return fail("MP3 files are limited to 6 MiB");
    if (type_ != Type::Disk && type_ != Type::Rom && type_ != Type::Mp3 &&
        count > kMaxUploadBytes - written_)
        return fail("Uploads are limited to 1 MiB");
    if (count > SIZE_MAX - written_) return fail("Upload size overflow");
    if (!bytes || file_.write(bytes, count) != count)
        return fail("Could not write upload");
    written_ += count;
}

bool ControlPanelUpload::write(const uint8_t *bytes, size_t count)
{
    if (!file_ || ended_) return false;
    append(bytes, count);
    return !error_;
}

void ControlPanelUpload::end(size_t expected)
{
    if (!file_) return;
    if (expected != written_) return fail("Incomplete upload");
    ended_ = true;
    file_.close();
}

void ControlPanelUpload::receive(const HTTPUpload &upload)
{
    if (upload.status == UPLOAD_FILE_ABORTED)
        return fail("Upload was cancelled");
    if (upload.status == UPLOAD_FILE_WRITE)
        write(upload.buf, upload.currentSize);
    if (upload.status == UPLOAD_FILE_END)
        end(upload.totalSize);
}

const char *ControlPanelUpload::commit()
{
    if (error_) return error_;
    if (!ended_ || !written_) return "No complete file was uploaded";
    File staged = LittleFS.open(temporary_.c_str(), "r");
    if (!staged || staged.size() != written_) return "Incomplete upload";
    if (type_ == Type::Rom && written_ != 128U * 1024U)
        return "The Macintosh Plus ROM must be exactly 128 KiB";
    if (type_ == Type::Disk && written_ % 512)
        return "A disk image must be 512-byte aligned";
    if (type_ == Type::Mp3)
    {
        uint8_t header[3];
        if (staged.read(header, sizeof(header)) != sizeof(header) ||
            (memcmp(header, "ID3", 3) && !(header[0] == 0xFF && (header[1] & 0xE0) == 0xE0)))
            return "Invalid MP3 signature";
        if (LittleFS.exists(target_.c_str()))
            return "Sound filename is already in use";
    }
    const bool image = type_ == Type::Png || type_ == Type::Jpeg;
    const bool valid = !image || valid_signature(staged, type_);
    staged.close();
    if (!valid || (image && !decodes(temporary_)))
        return "Invalid or oversized image";

    // LittleFS and the desktop overlay both replace by rename. If a volume
    // refuses replacement, fail closed: never unlink or move the original.
    if (!LittleFS.rename(temporary_.c_str(), target_.c_str()))
        return "Could not install upload";
    temporary_.clear();
    if (image)
        lv_image_cache_drop((String("S:") + target_).c_str());
    return nullptr;
}

const char *ControlPanelUpload::finish()
{
    const char *error = commit();
    reset();
    return error;
}

bool ControlPanelUpload::saveJson(const String &target, const String &json)
{
    ControlPanelUpload upload;
    upload.begin(target, Type::Json);
    upload.append(reinterpret_cast<const uint8_t *>(json.c_str()), json.length());
    if (upload.file_) upload.file_.close();
    upload.ended_ = true;
    return upload.finish() == nullptr;
}
