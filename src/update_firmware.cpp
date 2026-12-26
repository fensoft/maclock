#ifndef MACLOCK_LOCAL
#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include "update_operations.h"
#include <Update.h>
using namespace update_detail;
#endif

void FirmwareStream::begin(FirmwareFormat format, size_t expected, SHA256Builder *manifest_hash)
{
    reset();
    format_ = format;
    expected_ = expected;
    manifest_hash_ = manifest_hash;
    if (format_ == FirmwareFormat::SignedUf2) uf2_.begin();
}

void FirmwareStream::reset()
{
    if (started_ && Update.isRunning()) Update.abort();
    started_ = false;
    received_ = 0;
    manifest_hash_ = nullptr;
    format_ = FirmwareFormat::Missing;
}

bool FirmwareStream::write(const uint8_t *data, size_t length, String &error)
{
    if (length > (expected_ ? expected_ : kAppSlotSize) - received_)
    {
        error = "Firmware exceeds the expected image size";
        return false;
    }
    if (manifest_hash_) manifest_hash_->add(data, length);
    if (!started_)
    {
        const size_t room = sizeof prefix_ - received_;
        const size_t n = length < room ? length : room;
        memcpy(prefix_ + received_, data, n);
        received_ += n;
        data += n;
        length -= n;
        if (received_ < sizeof prefix_) return true;
        if (!validate_firmware_prefix(prefix_, sizeof prefix_, error)) return false;
        started_ = Update.begin(expected_ ? expected_ : UPDATE_SIZE_UNKNOWN, U_FLASH);
        if (!started_ || Update.write(prefix_, sizeof prefix_) != sizeof prefix_)
        {
            error = Update.errorString();
            return false;
        }
    }
    if (length && Update.write(const_cast<uint8_t *>(data), length) != length)
    {
        error = Update.errorString();
        return false;
    }
    received_ += length;
    return true;
}

bool FirmwareStream::append(const uint8_t *data, size_t length, String &error)
{
    if (format_ == FirmwareFormat::Bin) return write(data, length, error);
    if (format_ != FirmwareFormat::SignedUf2 ||
        !uf2_.append(data, length, expected_ ? expected_ : kAppSlotSize,
                     [&](const uint8_t *bytes, size_t n) { return write(bytes, n, error); }))
    {
        if (!error.length()) error = "Invalid Maclock UF2 blocks";
        return false;
    }
    return true;
}

bool FirmwareStream::verify(String &error)
{
    if (!started_ || received_ <= sizeof prefix_ || (expected_ && received_ != expected_))
    {
        error = "The firmware image is incomplete";
        return false;
    }
    if (format_ == FirmwareFormat::SignedUf2 && !uf2_.finish())
    {
        error = "Missing or invalid Maclock UF2 signature";
        return false;
    }
    return true;
}
#endif
