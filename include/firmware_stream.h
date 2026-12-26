#pragma once

#ifndef MACLOCK_UPDATE_TEST_DOUBLES
#include <Arduino.h>
#include <esp_app_desc.h>
#include <esp_app_format.h>
static constexpr size_t kFirmwarePrefixSize =
    sizeof(esp_image_header_t) +
    sizeof(esp_image_segment_header_t) +
    sizeof(esp_app_desc_t);
#endif
#include "signed_uf2.h"
#include "update_policy.h"

// Both OTA and multipart uploads stage only decoded application bytes.
// The caller owns Update.end(): it must also validate the HTTP transaction
// and, for GitHub, the signed manifest digest and the pending-boot journal.
class FirmwareStream
{
public:
    void begin(update_detail::FirmwareFormat format, size_t expected = 0,
               SHA256Builder *manifest_hash = nullptr);
    bool append(const uint8_t *data, size_t length, String &error);
    bool verify(String &error);
    void reset();
    bool active() const { return started_; }

private:
    bool write(const uint8_t *data, size_t length, String &error);

    update_detail::FirmwareFormat format_ = update_detail::FirmwareFormat::Missing;
    SignedUf2 uf2_;
    SHA256Builder *manifest_hash_ = nullptr;
    size_t expected_ = 0;
    size_t received_ = 0;
    bool started_ = false;
    alignas(4) uint8_t prefix_[kFirmwarePrefixSize] = {};
};
