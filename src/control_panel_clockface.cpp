#include "project_file.h"
#include "control_panel.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <NetworkClient.h>
#include <WebServer.h>
#include <lvgl.h>
#include "src/misc/cache/instance/lv_image_cache.h"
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
    return (length >= 4 &&
            strcasecmp(name.c_str() + length - 4, ".jpg") == 0) ||
           (length >= 5 &&
            strcasecmp(name.c_str() + length - 5, ".jpeg") == 0);
}

static String safe_photo_name(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() < 72; ++i)
    {
        const char c = source[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_')
            name += c;
        else if (c == '.' || c == ' ')
            name += c == ' ' ? '-' : c;
    }
    if (!is_jpeg_name(name))
        return String();
    return name;
}

String safe_clockface_name_impl(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() < 48; ++i)
    {
        const char c = source[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_')
            name += c;
    }
    return name;
}

static String safe_clockface_asset_name(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() < 64; ++i)
    {
        const char c = source[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.')
            name += c;
    }
    const size_t length = name.length();
    return length >= 4 &&
            strcasecmp(name.c_str() + length - 4, ".png") == 0
        ? name : String();
}

static bool clockface_has_suffix(
    const String &value, const char *suffix)
{
    const size_t value_length = value.length();
    const size_t suffix_length = suffix ? strlen(suffix) : 0;
    return suffix_length <= value_length &&
        strcmp(value.c_str() + value_length - suffix_length, suffix) == 0;
}

static void send_clockface_file(ControlPanelService &panel, File &file, const char *mime)
{
    panel.state().server.sendHeader("Cache-Control", "no-store");
    panel.state().server.setContentLength(file.size());
    panel.state().server.send(200, mime, "");
    uint8_t buffer[1024];
    while (file.position() < file.size())
    {
        const size_t count = file.read(buffer, sizeof(buffer));
        if (!count)
            break;
        panel.state().server.sendContent(
            reinterpret_cast<const char *>(buffer), count);
    }
}

static bool requested_clockface_name(ControlPanelService &panel, String &name)
{
    if (!panel.state().server.hasArg("face") && !panel.state().server.hasArg("name"))
        return false;
    name = safe_clockface_name_impl(
        panel.state().server.hasArg("face") ? panel.state().server.arg("face") :
                                  panel.state().server.arg("name"));
    return name.length() > 0;
}

static void send_clockface_list(ControlPanelService &panel)
{
    LittleFS.mkdir("/clockface");
    JsonDocument document;
    JsonArray faces = document["faces"].to<JsonArray>();
    File directory = LittleFS.open("/clockface");
    if (directory && directory.isDirectory())
    {
        for (File file = directory.openNextFile(); file;
             file = directory.openNextFile())
        {
            const String path = file.name();
            if (file.isDirectory())
            {
                const int slash = path.lastIndexOf("/");
                const String name = safe_clockface_name_impl(
                    path.substring(slash + 1));
                File project = name.length() ? LittleFS.open(
                    (String("/clockface/") + name + "/clockface.json").c_str(),
                    "r") : File();
                if (project)
                {
                    faces.add(name);
                    project.close();
                }
            }
        }
        directory.close();
    }
    send_json(panel, document);
}

static void send_clockface_fonts(ControlPanelService &panel)
{
    struct FontInfo
    {
        const char *id;
        uint8_t size;
        bool digits_only;
    };
    static constexpr FontInfo fonts[] = {
        {"lv_font_chicago_8", 8, false},
        {"lv_font_chicago_24", 24, false},
        {"lv_font_chicago_32", 32, false},
        {"lv_font_chicago_48", 48, false},
        {"lv_font_chicago_digits_6", 6, true},
        {"lv_font_chicago_digits_10", 10, true},
        {"lv_font_chicago_digits_40", 40, true},
        {"lv_font_chicago_digits_56", 56, true},
        {"lv_font_seven_segment_24", 24, false},
        {"lv_font_seven_segment_48", 48, false},
        {"lv_font_seven_segment_64", 64, false},
        {"lv_font_seven_segment_80", 80, false},
        {"lv_font_seven_segment_96", 96, false},
    };
    JsonDocument document;
    JsonArray result = document["fonts"].to<JsonArray>();
    for (const FontInfo &font : fonts)
    {
        JsonObject entry = result.add<JsonObject>();
        entry["id"] = font.id;
        entry["size"] = font.size;
        entry["digitsOnly"] = font.digits_only;
        entry["pixelPerfect"] = true;
    }
    send_json(panel, document);
}

static const lv_font_t *clockface_font(const String &id)
{
    if (id == "lv_font_chicago_8") return &lv_font_chicago_8;
    if (id == "lv_font_chicago_24") return &lv_font_chicago_24;
    if (id == "lv_font_chicago_32") return &lv_font_chicago_32;
    if (id == "lv_font_chicago_48") return &lv_font_chicago_48;
    if (id == "lv_font_chicago_digits_6") return &lv_font_chicago_digits_6;
    if (id == "lv_font_chicago_digits_10") return &lv_font_chicago_digits_10;
    if (id == "lv_font_chicago_digits_40") return &lv_font_chicago_digits_40;
    if (id == "lv_font_chicago_digits_56") return &lv_font_chicago_digits_56;
    if (id == "lv_font_seven_segment_24") return &lv_font_seven_segment_24;
    if (id == "lv_font_seven_segment_48") return &lv_font_seven_segment_48;
    if (id == "lv_font_seven_segment_64") return &lv_font_seven_segment_64;
    if (id == "lv_font_seven_segment_80") return &lv_font_seven_segment_80;
    if (id == "lv_font_seven_segment_96") return &lv_font_seven_segment_96;
    return nullptr;
}

static void send_clockface_glyph(ControlPanelService &panel)
{
    const String spec = panel.state().server.arg("spec");
    const int separator = spec.lastIndexOf("__");
    const String font_id = separator > 0 ?
        spec.substring(0, separator) : String();
    const lv_font_t *font = clockface_font(font_id);
    const uint32_t code = static_cast<uint32_t>(
        strtoul(separator > 0 ? spec.substring(separator + 2).c_str() :
                              "0", nullptr, 10));
    if (!font || code < 0x20 || code > 0xFF)
    {
        send_result(panel, false, "Invalid clock-face glyph", 400);
        return;
    }
    lv_font_glyph_dsc_t glyph{};
    if (!lv_font_get_glyph_dsc(font, &glyph, code, 0))
    {
        send_result(panel, false, "Glyph is unavailable", 404);
        return;
    }
    glyph.req_raw_bitmap = 1;
    const uint8_t *bitmap = static_cast<const uint8_t *>(
        font->get_glyph_bitmap(&glyph, nullptr));
    if (!bitmap && glyph.box_w && glyph.box_h)
    {
        lv_font_glyph_release_draw_data(&glyph);
        send_result(panel, false, "Glyph bitmap is unavailable", 404);
        return;
    }
    String pixels;
    pixels.reserve(glyph.box_w * glyph.box_h);
    uint32_t bit = 0;
    for (uint16_t y = 0; y < glyph.box_h; ++y)
        for (uint16_t x = 0; x < glyph.box_w; ++x, ++bit)
            pixels += bitmap[bit / 8] & (0x80U >> (bit & 7)) ? '1' : '0';
    lv_font_glyph_release_draw_data(&glyph);
    JsonDocument document;
    document["advance"] = glyph.adv_w;
    document["width"] = glyph.box_w;
    document["height"] = glyph.box_h;
    document["offsetX"] = glyph.ofs_x;
    document["offsetY"] = glyph.ofs_y;
    document["lineHeight"] = font->line_height;
    document["baseLine"] = font->base_line;
    document["pixels"] = pixels;
    send_json(panel, document);
}

static void send_clockface_project(ControlPanelService &panel)
{
    String name;
    const String path = requested_clockface_name(panel, name)
        ? String("/clockface/") + name + "/clockface.json" : String();
    File file = path.length() ? LittleFS.open(path.c_str(), "r") : File();
    if (!file)
    {
        send_result(panel, false, "Clock face not found", 404);
        return;
    }
    send_clockface_file(panel, file, "application/json");
    file.close();
}

static void send_clockface_assets(ControlPanelService &panel)
{
    String name;
    if (!requested_clockface_name(panel, name))
    {
        send_result(panel, false, "Clock face not found", 404);
        return;
    }
    JsonDocument document;
    JsonArray assets = document["assets"].to<JsonArray>();
    File directory = LittleFS.open((String("/clockface/") + name).c_str());
    if (!directory || !directory.isDirectory())
    {
        send_result(panel, false, "Clock face not found", 404);
        return;
    }
    for (File file = directory.openNextFile(); file;
         file = directory.openNextFile())
    {
        if (file.isDirectory())
            continue;
        const String path = file.name();
        const int slash = path.lastIndexOf("/");
        const String asset = safe_clockface_asset_name(
            slash >= 0 ? path.substring(slash + 1) : path);
        if (asset.length())
            assets.add(asset);
    }
    directory.close();
    send_json(panel, document);
}

static void save_clockface_project(ControlPanelService &panel)
{
    if (!allow_project_write(panel)) return;
    String name;
    const String json = panel.state().server.arg("json");
    if (!requested_clockface_name(panel, name) || name.length() >= AppSettings::kCustomClockFaceNameMax || !json.length() ||
        json.length() > ProjectContract::MaxBytes)
    {
        send_result(panel, false, "Invalid clock face project", 400);
        return;
    }
    JsonDocument document;
    if (deserializeJson(document, json) ||
        !ProjectContract::valid(document, false, json.length()))
    {
        send_result(panel, false, "Invalid clock face JSON", 400);
        return;
    }
    LittleFS.mkdir("/clockface");
    LittleFS.mkdir((String("/clockface/") + name).c_str());
    const String directory = String("/clockface/") + name;
    if ((panel.state().server.arg("create") == "1" && LittleFS.exists((directory + "/clockface.json").c_str())) ||
        !ProjectContract::ready(document, directory))
    {
        send_result(panel, false, "Project exists or a referenced asset is missing", 409);
        return;
    }
    if (!ControlPanelUpload::saveJson(
            String("/clockface/") + name + "/clockface.json", json))
    {
        send_result(panel, false, "Could not save clock face", 500);
        return;
    }
    if (panel.state().events) panel.state().events->clockProjectCommitted(name.c_str());
    send_result(panel, true, "Clock face saved");
}

static void select_clockface_project(ControlPanelService &panel)
{
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service is unavailable", 503);
        return;
    }
    String name;
    const bool clear = panel.state().server.arg("clear") == "1";
    if (!clear && !requested_clockface_name(panel, name))
    {
        send_result(panel, false, "Invalid clock face name", 400);
        return;
    }
    const ControlPanelSnapshot snapshot = panel.state().events->controlPanelSnapshot();
    if (!clear && !ProjectContract::validFile(
            String("/clockface/") + name + "/clockface.json", false, snapshot.settings.language))
    {
        send_result(panel, false, "Clock face not found", 404);
        return;
    }
    const bool applied = panel.state().events->applyControlAppearance(
        snapshot.settings.language, snapshot.brightness,
        snapshot.settings.face_customization, snapshot.settings.time_format,
        clear ? "" : name.c_str(), snapshot.settings.loading_screen);
    send_result(panel, applied, applied ? "Clock face selected" : "Clock face was not selected", applied ? 200 : 500);
}

static void receive_clockface_asset_upload(ControlPanelService &panel)
{
    auto &state = panel.state();
    HTTPUpload &upload = state.server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        if (LittleFS.exists(kBatchIndex))
        {
            // Reject START before creating a project directory or temp file.
            state.clockface_upload.reset();
            return;
        }
        String target;
        String project;
        const String name = safe_clockface_asset_name(upload.filename);
        if (requested_clockface_name(panel, project) && name.length() && name == upload.filename)
        {
            LittleFS.mkdir("/clockface");
            LittleFS.mkdir((String("/clockface/") + project).c_str());
            const String directory = String("/clockface/") + project;
            target = directory + "/" + name;
            if (name.startsWith("rev_"))
            {
                state.revision_upload_seen = true;
                state.revision_upload_ms = millis();
            }
            if ((state.server.arg("create") == "1" && LittleFS.exists((directory + "/clockface.json").c_str())) ||
                (state.server.arg("fresh") == "1" && LittleFS.exists(target.c_str())))
                target.clear();
        }
        state.clockface_upload.begin(target, ControlPanelUpload::Type::Png);
    }
    else
        state.clockface_upload.receive(upload);
}

static void finish_clockface_asset_upload(ControlPanelService &panel)
{
    if (!allow_project_write(panel))
    {
        panel.state().clockface_upload.reset();
        return;
    }
    const char *error = panel.state().clockface_upload.finish();
    send_result(panel, !error, error ? error : "Clock-face asset saved", error ? 400 : 200);
}

static void send_clockface_asset(ControlPanelService &panel)
{
    String face;
    const String asset = safe_clockface_asset_name(panel.state().server.arg("name"));
    if (!requested_clockface_name(panel, face) || !asset.length())
    {
        send_result(panel, false, "Clock-face asset not found", 404);
        return;
    }
    File file = LittleFS.open(
        (String("/clockface/") + face + "/" + asset).c_str(), "r");
    if (!file)
    {
        send_result(panel, false, "Clock-face asset not found", 404);
        return;
    }
    send_clockface_file(panel, file, "image/png");
    file.close();
}

// publishRevision emits exactly rev_<12 lowercase hex bytes>_<layer index>.png.
// Do not infer ownership of other PNGs from their absence in a manifest.
static bool revision_image(const String &name)
{
    const size_t n = name.length();
    const char *s = name.c_str();
    if ((n != 34 && n != 35) || !name.startsWith("rev_") ||
        strspn(s + 4, "0123456789abcdef") != 24 || s[28] != '_' ||
        strcmp(s + n - 4, ".png") || strspn(s + 29, "0123456789") != n - 33)
        return false;
    return (n == 34 || s[29] != '0') && atoi(s + 29) < int(ProjectContract::MaxObjects);
}

static bool unused_revision(const JsonDocument &project, const String &asset)
{
    return revision_image(asset) && ProjectContract::hasAssets(project, [&](const char *used) {
        return strcasecmp(asset.c_str(), used) != 0;
    });
}

static void project_orphans(ControlPanelService &panel, bool remove)
{
    if (remove && !allow_project_write(panel)) return;
    const String kind = panel.state().server.arg("kind");
    const bool loading = kind == "loading";
    const String name = panel.state().server.arg("name");
    if ((!loading && kind != "clockface") || !name.length() ||
        (loading ? safe_loading_name(name) : safe_clockface_name(name)) != name)
        return send_result(panel, false, "Invalid project", 400);

    const auto &state = panel.state();
    if (ConfigurationArchive::recoveryPending() || panel.backgroundNetworkActive() ||
        (state.revision_upload_seen && uint32_t(millis() - state.revision_upload_ms) < 30000))
        return send_result(panel, false, "Transfer in progress; try again shortly", 409);

    // Re-open the committed manifest on every POST, even after a successful preview.
    const String root = String("/") + kind + "/" + name;
    File manifest = LittleFS.open((root + "/" + kind + ".json").c_str(), "r");
    JsonDocument project;
    if (!manifest || manifest.isDirectory() || manifest.size() > ProjectContract::MaxBytes ||
        deserializeJson(project, manifest) || !ProjectContract::valid(project, loading, manifest.size()) ||
        (project["protected"] | false))
        return send_result(panel, false, "Invalid or protected project", 409);
    manifest.close();
    if (!ProjectContract::ready(project, root))
        return send_result(panel, false, "Incomplete project", 409);

    if (remove)
    {
        const String asset = panel.state().server.arg("confirm");
        if (!unused_revision(project, asset))
            return send_result(panel, false, "Not an unused revision", 409);
        const String path = root + "/" + asset;
        File image = LittleFS.open(path.c_str(), "r");
        if (!image || image.isDirectory() || String(image.size()) != panel.state().server.arg("bytes"))
            return send_result(panel, false, "Image changed; preview again", 409);
        image.close();
        if (!LittleFS.remove(path.c_str()))
            return send_result(panel, false, "Image removal failed", 500);
        lv_image_cache_drop((String("S:") + path).c_str());
        return send_result(panel, true, "Unused image removed");
    }

    File directory = LittleFS.open(root.c_str());
    if (!directory || !directory.isDirectory()) return send_result(panel, false, "Missing project", 404);
    JsonDocument response;
    JsonArray images = response["images"].to<JsonArray>();
    for (File entry = directory.openNextFile(); entry; entry = directory.openNextFile())
    {
        if (entry.isDirectory()) continue;
        const String path = entry.name();
        const String asset = path.substring(path.lastIndexOf("/") + 1);
        if (!unused_revision(project, asset)) continue;
        if (images.size() >= 16) break; // Bound response memory and confirmation size.
        JsonObject image = images.add<JsonObject>();
        image["name"] = asset;
        image["bytes"] = entry.size();
    }
    if (response.overflowed()) return send_result(panel, false, "Preview unavailable", 503);
    send_json(panel, response);
}

void register_control_panel_clockface_routes_impl(ControlPanelService &panel)
{
    auto &server = panel.state().server;
    maintenance_route(panel, "/api/project/orphans", HTTP_GET, [&panel] { project_orphans(panel, false); });
    maintenance_route(panel, "/api/project/orphans", HTTP_POST, [&panel] { project_orphans(panel, true); });
    server.on("/api/clockface/list", HTTP_GET, panel_handler<send_clockface_list>(panel));
    server.on("/api/clockface/fonts", HTTP_GET, panel_handler<send_clockface_fonts>(panel));
    server.on("/api/clockface/glyph", HTTP_GET, panel_handler<send_clockface_glyph>(panel));
    server.on("/api/clockface/project", HTTP_GET, panel_handler<send_clockface_project>(panel));
    server.on("/api/clockface/assets", HTTP_GET, panel_handler<send_clockface_assets>(panel));
    server.on("/api/clockface/project", HTTP_POST, panel_handler<save_clockface_project>(panel));
    server.on("/api/clockface/select", HTTP_POST, panel_handler<select_clockface_project>(panel));
    server.on("/api/clockface/asset", HTTP_GET, panel_handler<send_clockface_asset>(panel));
    server.on("/api/clockface/asset/upload", HTTP_POST, panel_handler<finish_clockface_asset_upload>(panel), panel_handler<receive_clockface_asset_upload>(panel));
}
} // namespace

String safe_clockface_name(const String &source)
{
    return safe_clockface_name_impl(source);
}

void register_control_panel_clockface_routes(ControlPanelService &panel)
{
    register_control_panel_clockface_routes_impl(panel);
}
