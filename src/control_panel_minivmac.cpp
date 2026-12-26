#include "transfer_slices.h"
#include "media_provision.h"
#include "control_panel.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <NetworkClient.h>
#include <WebServer.h>
#include <lvgl.h>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
#include <WiFiClient.h>
#include <SHA2Builder.h>
#include <esp_heap_caps.h>
#include <miniz.h>
#else
#include <zlib.h>
#endif

#include "audio_volume.h"
#include "brightness.h"
#include "configuration_archive.h"
#include "control_panel_page.h"
#include "control_panel_sound_library.h"

LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_24);
LV_FONT_DECLARE(lv_font_chicago_32);
LV_FONT_DECLARE(lv_font_chicago_48);
LV_FONT_DECLARE(lv_font_chicago_digits_6);
LV_FONT_DECLARE(lv_font_chicago_digits_10);
LV_FONT_DECLARE(lv_font_chicago_digits_40);
LV_FONT_DECLARE(lv_font_chicago_digits_56);
LV_FONT_DECLARE(lv_font_seven_segment_24);
LV_FONT_DECLARE(lv_font_seven_segment_48);
LV_FONT_DECLARE(lv_font_seven_segment_64);
LV_FONT_DECLARE(lv_font_seven_segment_80);
LV_FONT_DECLARE(lv_font_seven_segment_96);

#include "control_panel_internal.h"

namespace
{

static bool minivmac_slot(
    const String &slot, String &path, String &display_name)
{
    if (slot == "rom")
    {
        path = "/vMac.ROM";
        display_name = "vMac.ROM";
        return true;
    }
    if (!slot.startsWith("disk"))
        return false;
    const int number = atoi(slot.substring(4).c_str());
    if (number < 1 || number > 6 ||
        slot != String("disk") + number)
        return false;
    path = String("/disk") + number + ".dsk";
    display_name = String("disk") + number + ".dsk";
    return true;
}

static void send_minivmac_files(ControlPanelService &panel)
{
    JsonDocument document;
    document["provisioning"] = panel.backgroundNetworkActive();
    JsonArray files = document["files"].to<JsonArray>();
    for (int index = 0; index <= 6; ++index)
    {
        const String slot =
            index == 0 ? "rom" : String("disk") + index;
        String path;
        String name;
        minivmac_slot(slot, path, name);
        JsonObject entry = files.add<JsonObject>();
        entry["slot"] = slot;
        entry["name"] = name;
        entry["exists"] = LittleFS.exists(path.c_str());
        if (entry["exists"].as<bool>())
        {
            File file = LittleFS.open(path.c_str(), "r");
            entry["size"] = file ? file.size() : 0;
            file.close();
        }
        else
            entry["size"] = 0;
    }
    send_json(panel, document);
}
static void download_minivmac_file(ControlPanelService &panel)
{
    String path;
    String name;
    if (!panel.state().server.hasArg("slot") ||
        !minivmac_slot(panel.state().server.arg("slot"), path, name))
    {
        send_result(panel, false, "Invalid Mini vMac file slot", 400);
        return;
    }
    File file = LittleFS.open(path.c_str(), "r");
    if (!file)
    {
        send_result(panel, false, "Mini vMac file not found", 404);
        return;
    }
    panel.state().server.sendHeader(
        "Content-Disposition",
        String("attachment; filename=\"") + name + "\"");
    panel.state().server.sendHeader("Cache-Control", "no-store");
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service unavailable", 503);
        return;
    }
    TransferSlices slices(panel.state().server, *panel.state().events);
    panel.state().server.setContentLength(file.size());
    panel.state().server.send(200, "application/octet-stream", "");
    uint8_t buffer[1024];
    while (file.position() < file.size())
    {
        const size_t count = file.read(buffer, sizeof(buffer));
        if (!count || !slices.sendData(buffer, count))
        {
#ifndef MACLOCK_LOCAL
            panel.state().server.client().stop();
#endif
            break;
        }
    }
    file.close();
}

static void receive_minivmac_upload(ControlPanelService &panel)
{
    auto &state = panel.state();
    const HTTPUpload &part = panel.state().server.upload();
    if (part.status != UPLOAD_FILE_START)
        return state.minivmac_upload.receive(part);
    if (state.provisioning.active())
        return state.minivmac_upload.fail("Provisioning in progress - try again");
    String target, name;
    if (!panel.state().server.hasArg("slot") || !minivmac_slot(panel.state().server.arg("slot"), target, name))
        return state.minivmac_upload.fail("Invalid Mini vMac file slot");
    state.minivmac_upload.begin(target, target == "/vMac.ROM"
        ? ControlPanelUpload::Type::Rom : ControlPanelUpload::Type::Disk);
}

static void finish_minivmac_upload(ControlPanelService &panel)
{
    auto &state = panel.state();
    if (state.provisioning.active())
        state.minivmac_upload.fail("Provisioning in progress - try again");
    const char *error = state.minivmac_upload.finish();
    send_result(panel, !error, error ? error : "Mini vMac file installed", error ? 400 : 200);
}

// Standard builds only accept owner-supplied media. Optional provisioning
// requires independently supplied digests and an explicit, authorized POST.
#if !defined(MACLOCK_LOCAL) && defined(MACLOCK_ROM_SHA256) && defined(MACLOCK_SYSTEM7_ZIP_SHA256)
static bool verified_download(const media_provision::Session &session, const char *path, const char *expected)
{
    File file = LittleFS.open(path, "r");
    if (!file || strlen(expected) != 64) return false;
    SHA256Builder digest;
    digest.begin();
    uint8_t bytes[1024];
    while (file.position() < file.size())
    {
        if (!session.running()) return false;
        const size_t count = file.read(bytes, sizeof(bytes));
        if (!count) return false;
        digest.add(bytes, count);
    }
    digest.calculate();
    return digest.toString().equalsIgnoreCase(expected);
}

static bool download_to_littlefs(ControlPanelService &panel,
    const media_provision::Session &session,
    const char *url, const char *path,
    const char *progress_message)
{
    control_panel_queue_download_progress(panel, progress_message, 0);
    WiFiClient client;
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (!session.running() || !http.begin(client, url) || http.GET() != HTTP_CODE_OK || !session.running())
    {
        http.end();
        return false;
    }
    File output = LittleFS.open(path, FILE_WRITE);
    if (!output)
    {
        http.end();
        return false;
    }
    auto *stream = http.getStreamPtr();
    if (!stream)
    {
        output.close();
        http.end();
        return false;
    }
    static constexpr size_t kDownloadBufferSize = 4096;
    uint8_t *buffer = static_cast<uint8_t *>(
        heap_caps_malloc(
            kDownloadBufferSize,
            MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM));
    if (!buffer)
        buffer = static_cast<uint8_t *>(
            heap_caps_malloc(
                kDownloadBufferSize, MALLOC_CAP_8BIT));
    if (!buffer)
    {
        output.close();
        http.end();
        LittleFS.remove(path);
        return false;
    }
    int remaining = http.getSize();
    const int total = remaining;
    int last_progress = -1;
    uint32_t last_data_ms = millis();
    bool ok = true;
    while (session.running() && http.connected() && remaining != 0)
    {
        const size_t available = stream->available();
        if (!available)
        {
            if (millis() - last_data_ms >= 15000)
            {
                ok = false;
                break;
            }
            delay(1);
            continue;
        }
        size_t wanted = min(available, kDownloadBufferSize);
        if (remaining > 0) wanted = min(wanted, static_cast<size_t>(remaining));
        const int count = stream->readBytes(buffer, wanted);
        if (count <= 0 ||
            output.write(buffer, count) != static_cast<size_t>(count))
        {
            ok = false;
            break;
        }
        if (remaining > 0)
            remaining -= count;
        last_data_ms = millis();
        const int progress =
            total > 0
                ? static_cast<int>(
                      (static_cast<uint64_t>(total - remaining) *
                       100) /
                      total)
                : 0;
        if (progress != last_progress)
        {
            last_progress = progress;
            control_panel_queue_download_progress(panel,
                progress_message, static_cast<uint8_t>(progress));
        }
        delay(0);
    }
    heap_caps_free(buffer);
    output.close();
    http.end();
    if (remaining > 0 || !session.running())
        ok = false;
    if (!ok)
        LittleFS.remove(path);
    return ok;
}

static uint16_t zip_u16(const uint8_t *data)
{
    return static_cast<uint16_t>(data[0]) |
           (static_cast<uint16_t>(data[1]) << 8);
}

static uint32_t zip_u32(const uint8_t *data)
{
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}

static bool inflate_zip_entry(
    const media_provision::Session &session,
    File &input, File &output, size_t compressed_size,
    size_t uncompressed_size)
{
    (void)uncompressed_size;
    auto allocate_buffer = [](size_t size) -> void *
    {
        void *buffer = heap_caps_malloc(
            size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        return buffer ? buffer : malloc(size);
    };
    auto *dictionary = static_cast<uint8_t *>(
        allocate_buffer(TINFL_LZ_DICT_SIZE));
    auto *compressed = static_cast<uint8_t *>(
        allocate_buffer(4096));
    auto *decompressor = static_cast<tinfl_decompressor *>(
        allocate_buffer(sizeof(tinfl_decompressor)));
    if (!dictionary || !compressed || !decompressor)
    {
        free(decompressor);
        free(compressed);
        free(dictionary);
        return false;
    }
    tinfl_init(decompressor);
    size_t remaining = compressed_size;
    size_t available = 0;
    size_t input_offset = 0;
    size_t output_offset = 0;
    tinfl_status status = TINFL_STATUS_NEEDS_MORE_INPUT;
    while (session.running() && status != TINFL_STATUS_DONE)
    {
        if (!available)
        {
            const size_t count = min(remaining, size_t(4096));
            if (!count || input.read(compressed, count) != count)
                break;
            remaining -= count;
            available = count;
            input_offset = 0;
        }
        size_t consumed = available;
        size_t produced = TINFL_LZ_DICT_SIZE - output_offset;
        const mz_uint32 flags =
            remaining ? TINFL_FLAG_HAS_MORE_INPUT : 0;
        status = tinfl_decompress(
            decompressor, compressed + input_offset, &consumed,
            dictionary, dictionary + output_offset, &produced,
            flags);
        input_offset += consumed;
        available -= consumed;
        if (produced)
        {
            if (output.write(
                    dictionary + output_offset, produced) != produced)
                status = TINFL_STATUS_FAILED;
            output_offset =
                (output_offset + produced) % TINFL_LZ_DICT_SIZE;
        }
        if (status < TINFL_STATUS_DONE)
            break;
        delay(0);
    }
    free(decompressor);
    free(compressed);
    free(dictionary);
    const bool ok = status == TINFL_STATUS_DONE;
    if (!ok)
        Serial.printf(
            "[Mini vMac] ZIP inflate failed: status=%d, remaining=%lu, buffered=%lu\n",
            static_cast<int>(status),
            static_cast<unsigned long>(remaining),
            static_cast<unsigned long>(available));
    return ok;
}

static bool extract_system7(
    const media_provision::Session &session,
    const char *zip_path, const char *disk_path)
{
    File input = LittleFS.open(zip_path, "r");
    if (!input)
    {
        Serial.println("[Mini vMac] Cannot open downloaded System 7 ZIP");
        return false;
    }
    bool local_header_found = false;
    uint8_t signature[4];
    const size_t search_limit = min(input.size(), size_t(4096));
    while (session.running() && input.position() + sizeof(signature) <= search_limit)
    {
        const size_t start = input.position();
        if (input.read(signature, sizeof(signature)) !=
            sizeof(signature))
            break;
        if (zip_u32(signature) == 0x04034b50UL)
        {
            local_header_found = input.seek(start);
            break;
        }
        if (!input.seek(start + 1))
            break;
    }
    if (!local_header_found)
        Serial.println("[Mini vMac] System 7 ZIP header not found");
    bool ok = false;
    size_t size = 0;
    while (
        session.running() && local_header_found &&
        input.size() - input.position() >= 30)
    {
        uint8_t header[30];
        const size_t header_size =
            input.read(header, sizeof(header));
        if (header_size != sizeof(header) ||
            zip_u32(header) != 0x04034b50UL)
            break;
        const uint16_t flags = zip_u16(header + 6);
        const uint16_t method = zip_u16(header + 8);
        const size_t compressed_size = zip_u32(header + 18);
        const size_t uncompressed_size = zip_u32(header + 22);
        const uint16_t name_length = zip_u16(header + 26);
        const uint16_t extra_length = zip_u16(header + 28);
        if ((flags & 0x08) || name_length >= 128)
            break;
        char name[128] = {};
        if (input.read(
                reinterpret_cast<uint8_t *>(name),
                name_length) != name_length ||
            !input.seek(input.position() + extra_length))
            break;
        if (strcasecmp(name, "System7.DSK") != 0)
        {
            if (!input.seek(input.position() + compressed_size))
                break;
            continue;
        }
        File output = LittleFS.open(disk_path, "w");
        if (!output)
            break;
        if (method == 0)
        {
            uint8_t buffer[4096];
            size_t remaining = compressed_size;
            ok = true;
            while (session.running() && remaining)
            {
                const size_t count = min(remaining, sizeof(buffer));
                if (input.read(buffer, count) != count ||
                    output.write(buffer, count) != count)
                {
                    ok = false;
                    break;
                }
                remaining -= count;
            }
        }
        else if (method == 8)
            ok = inflate_zip_entry(
                session, input, output, compressed_size, uncompressed_size);
        output.close();
        File installed = LittleFS.open(disk_path, "r");
        size = installed ? installed.size() : 0;
        ok = ok && size == uncompressed_size;
        installed.close();
        break;
    }
    input.close();
    if (!ok || !size || size % 512 != 0)
    {
        Serial.printf(
            "[Mini vMac] System 7 extraction failed: ok=%d, size=%lu\n",
            ok, static_cast<unsigned long>(size));
        LittleFS.remove(disk_path);
        return false;
    }
    Serial.printf(
        "[Mini vMac] Extracted System 7 disk: %lu bytes\n",
        static_cast<unsigned long>(size));
    return true;
}

static void provision_minivmac_defaults(ControlPanelService &panel, media_provision::Session &session)
{
    const bool ok = media_provision::provision(session, LittleFS,
        [&](const char *path, bool rom) {
            return download_to_littlefs(panel, session,
                rom ? "http://psychonaut.bplaced.net/MinivMac/vMac.ROM"
                    : "http://psychonaut.bplaced.net/MinivMac/MinivMac_disks/System7.zip",
                path, rom ? "Downloading Macintosh ROM..." : "Downloading System 7 disk...");
        },
        [&](const char *path, bool rom) {
            return verified_download(session, path, rom ? MACLOCK_ROM_SHA256 : MACLOCK_SYSTEM7_ZIP_SHA256);
        },
        [&](const char *archive, const char *disk) {
            control_panel_queue_download_progress(panel, "Installing System 7 disk...", 100);
            return extract_system7(session, archive, disk);
        });
    if (!ok) Serial.println("[Mini vMac] Media installation incomplete");
}

static void minivmac_bootstrap_task(void *context)
{
    auto *service = static_cast<ControlPanelService *>(context);
    auto &session = service->state().provisioning;
    provision_minivmac_defaults(*service, session);
    control_panel_queue_download_hide(*service);
    session.release();
    vTaskDelete(nullptr);
}

static bool start_minivmac_bootstrap_impl(ControlPanelService &service)
{
    auto &state = service.state();
    if (!state.progress_lock || (state.events && state.events->integrationBusy()) ||
        !state.provisioning.start())
        return false;
    if ((!LittleFS.exists("/vMac.ROM") || !LittleFS.exists("/disk1.dsk")) &&
        xTaskCreatePinnedToCore(minivmac_bootstrap_task, "minivmac_assets", 12288,
                                &service, 1, nullptr, 0) == pdPASS)
        return true;
    state.provisioning.release();
    return false;
}

#endif

void register_control_panel_minivmac_routes_impl(ControlPanelService &panel)
{
    auto &server = panel.state().server;
#if !defined(MACLOCK_LOCAL) && defined(MACLOCK_ROM_SHA256) && defined(MACLOCK_SYSTEM7_ZIP_SHA256)
    maintenance_route(panel, "/api/minivmac/provision", HTTP_POST, [&panel] {
        const bool started = start_minivmac_bootstrap_impl(panel);
        send_result(panel, started, started ? "Provision only missing media" : "Cannot start provisioning",
                    started ? 202 : 409);
    });
    maintenance_route(panel, "/api/minivmac/provision/cancel", HTTP_POST, [&panel] {
        const bool accepted = panel.state().provisioning.cancel();
        send_result(panel, accepted, accepted ? "Cancellation requested" : "No provisioning in progress",
                    accepted ? 202 : 409);
    });
#endif
    server.on("/api/minivmac/files", HTTP_GET, panel_handler<send_minivmac_files>(panel));
    maintenance_route(panel, "/api/minivmac/download", HTTP_GET, panel_handler<download_minivmac_file>(panel));
    maintenance_route(panel, "/api/minivmac/upload", HTTP_POST, panel_handler<finish_minivmac_upload>(panel), panel_handler<receive_minivmac_upload>(panel));
}
} // namespace

void register_control_panel_minivmac_routes(ControlPanelService &panel)
{
    register_control_panel_minivmac_routes_impl(panel);
}
