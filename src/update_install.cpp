#ifndef MACLOCK_LOCAL
#include "update_operations.h"
#include <esp_ota_ops.h>
#include <LittleFS.h>
#include <SHA2Builder.h>
#include "maclock_version.h"

namespace update_detail
{
bool validate_firmware_prefix(
    const uint8_t *data, size_t length, String &error)
{
    if (!data || length < kFirmwarePrefixSize)
    {
        error = "The firmware header is incomplete";
        return false;
    }
    const auto *header =
        reinterpret_cast<const esp_image_header_t *>(data);
    if (header->magic != ESP_IMAGE_HEADER_MAGIC ||
        header->segment_count == 0 ||
        header->segment_count > ESP_IMAGE_MAX_SEGMENTS)
    {
        error = "The upload is not an ESP32 application image";
        return false;
    }
    if (header->chip_id != ESP_CHIP_ID_ESP32S3)
    {
        error = "The firmware is not built for ESP32-S3";
        return false;
    }
    const auto *description = reinterpret_cast<const esp_app_desc_t *>(
        data + sizeof(esp_image_header_t) +
        sizeof(esp_image_segment_header_t));
    if (description->magic_word != ESP_APP_DESC_MAGIC_WORD ||
        strncasecmp(
            description->project_name, "maclock", 7) != 0)
    {
        error = "The firmware is not a Maclock application";
        return false;
    }
    return true;
}

bool validate_ota_partitions(size_t firmware_size, String &error)
{
    const esp_partition_t *running =
        esp_ota_get_running_partition();
    const esp_partition_t *target =
        esp_ota_get_next_update_partition(nullptr);
    if (!running || !target ||
        running->size != kAppSlotSize ||
        target->size != kAppSlotSize ||
        firmware_size == 0 ||
        firmware_size > target->size)
    {
        error =
            "This device needs the Maclock 1.0 USB repartition first";
        return false;
    }
    return true;
}

__attribute__((noinline))
bool hash_file(const char *path, String &digest)
{
    fs::File file = LittleFS.open(path, "r");
    if (!file)
        return false;
    SHA256Builder hash;
    hash.begin();
    uint8_t buffer[4096];
    while (file.available())
    {
        const size_t count = file.read(buffer, sizeof(buffer));
        if (!count)
        {
            file.close();
            return false;
        }
        hash.add(buffer, count);
    }
    file.close();
    hash.calculate();
    digest = hash.toString();
    return true;
}


} // namespace update_detail
#endif
