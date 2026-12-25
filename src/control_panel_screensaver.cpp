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

static bool is_jpeg_name(const String &name)
{
    const size_t length = name.length();
    return (length >= 4 && strcasecmp(name.c_str() + length - 4, ".jpg") == 0) ||
           (length >= 5 && strcasecmp(name.c_str() + length - 5, ".jpeg") == 0);
}

static String safe_photo_name(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() < 72; ++i)
    {
        const char c = source[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_') name += c;
        else if (c == '.' || c == ' ') name += c == ' ' ? '-' : c;
    }
    return is_jpeg_name(name) ? name : String();
}

static void send_screensaver_photos(ControlPanelService &panel)
{
    JsonDocument document;
    JsonArray photos = document["photos"].to<JsonArray>();
    File directory = LittleFS.open("/screensaver");
    if (directory && directory.isDirectory())
    {
        for (File file = directory.openNextFile(); file;
             file = directory.openNextFile())
        {
            const String path = file.name();
            if (file.isDirectory() || !is_jpeg_name(path))
                continue;
            const int slash = path.lastIndexOf("/");
            JsonObject photo = photos.add<JsonObject>();
            photo["name"] = slash >= 0 ? path.substring(slash + 1) : path;
            photo["size"] = file.size();
        }
        directory.close();
    }
    send_json(panel, document);
}

static bool requested_photo_path(ControlPanelService &panel, String &path)
{
    if (!panel.state().server.hasArg("name"))
        return false;
    const String name = safe_photo_name(panel.state().server.arg("name"));
    if (!name.length())
        return false;
    path = String("/screensaver/") + name;
    return true;
}

static void send_screensaver_photo(ControlPanelService &panel)
{
    String path;
    if (!requested_photo_path(panel, path) || !LittleFS.exists(path.c_str()))
    {
        send_result(panel, false, "Photo not found", 404);
        return;
    }
    File file = LittleFS.open(path.c_str(), "r");
    if (!file)
    {
        send_result(panel, false, "Photo could not be opened", 500);
        return;
    }
    panel.state().server.sendHeader("Cache-Control", "no-store");
    panel.state().server.setContentLength(file.size());
    panel.state().server.send(200, "image/jpeg", "");
    uint8_t buffer[1024];
    while (file.position() < file.size())
    {
        const size_t count = file.read(buffer, sizeof(buffer));
        if (!count)
            break;
        panel.state().server.sendContent(
            reinterpret_cast<const char *>(buffer), count);
    }
    file.close();
}

static void receive_screensaver_photo_upload(ControlPanelService &panel)
{
    auto &state = panel.state();
    HTTPUpload &upload = state.server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        String target;
        const String name = safe_photo_name(upload.filename);
        if (name.length() && name == upload.filename)
        {
            LittleFS.mkdir("/screensaver");
            target = String("/screensaver/") + name;
        }
        state.photo_upload.begin(target, ControlPanelUpload::Type::Jpeg);
    }
    else
        state.photo_upload.receive(upload);
}

static void finish_screensaver_photo_upload(ControlPanelService &panel)
{
    const char *error = panel.state().photo_upload.finish();
    send_result(panel, !error, error ? error : "Photo uploaded", error ? 400 : 200);
}

static void delete_screensaver_photo(ControlPanelService &panel)
{
    String path;
    if (!requested_photo_path(panel, path) || !LittleFS.exists(path.c_str()))
    {
        send_result(panel, false, "Photo not found", 404);
        return;
    }
    send_result(panel,
        LittleFS.remove(path.c_str()),
        "Photo deleted");
}

void register_control_panel_screensaver_routes_impl(ControlPanelService &panel)
{
    auto &server = panel.state().server;
    server.on("/api/screensaver/photos", HTTP_GET, panel_handler<send_screensaver_photos>(panel));
    server.on("/api/screensaver/photo", HTTP_GET, panel_handler<send_screensaver_photo>(panel));
    server.on("/api/screensaver/photo/upload", HTTP_POST, panel_handler<finish_screensaver_photo_upload>(panel), panel_handler<receive_screensaver_photo_upload>(panel));
    server.on("/api/screensaver/photo/delete", HTTP_POST, panel_handler<delete_screensaver_photo>(panel));
}
} // namespace

void register_control_panel_screensaver_routes(ControlPanelService &panel)
{
    register_control_panel_screensaver_routes_impl(panel);
}
