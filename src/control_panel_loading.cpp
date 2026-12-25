#include "project_references.h"
#include "control_panel_internal.h"

namespace
{
String safe_loading_name_impl(const String &source)
{
    if (!source.length() || source.length() > 48) return String();
    for (size_t i = 0; i < source.length(); ++i)
    {
        const char c = source[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return String();
    }
    return source;
}

String safe_loading_asset_name(const String &source)
{
    String name;
    for (size_t i = 0; i < source.length() && name.length() < 64; ++i)
    {
        const char c = source[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.')
            name += c;
    }
    const size_t length = name.length();
    return length >= 4 &&
            strcasecmp(name.c_str() + length - 4, ".png") == 0
        ? name : String();
}

bool requested_loading_name(String &name)
{
    if (!active_control_panel->state().server.hasArg("screen") &&
        !active_control_panel->state().server.hasArg("name"))
        return false;
    name = safe_loading_name_impl(active_control_panel->state().server.hasArg("screen")
        ? active_control_panel->state().server.arg("screen")
        : active_control_panel->state().server.arg("name"));
    return name.length() > 0;
}

void send_loading_file(File &file, const char *mime)
{
    WebServer &server = active_control_panel->state().server;
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(file.size());
    server.send(200, mime, "");
    uint8_t buffer[1024];
    while (file.position() < file.size())
    {
        const size_t count = file.read(buffer, sizeof(buffer));
        if (!count) break;
        server.sendContent(reinterpret_cast<const char *>(buffer), count);
    }
}

void send_loading_list()
{
    LittleFS.mkdir("/loading");
    JsonDocument document;
    JsonArray screens = document["screens"].to<JsonArray>();
    File directory = LittleFS.open("/loading");
    if (directory && directory.isDirectory())
    {
        for (File file = directory.openNextFile(); file;
             file = directory.openNextFile())
        {
            if (!file.isDirectory()) continue;
            const String path = file.name();
            const int slash = path.lastIndexOf("/");
            const String name = safe_loading_name_impl(path.substring(slash + 1));
            File project = name.length() ? LittleFS.open(
                (String("/loading/") + name + "/loading.json").c_str(), "r") : File();
            if (project)
            {
                screens.add(name);
                project.close();
            }
        }
        directory.close();
    }
    send_json(document);
}

void send_loading_project()
{
    String name;
    const String path = requested_loading_name(name)
        ? String("/loading/") + name + "/loading.json" : String();
    File file = path.length() ? LittleFS.open(path.c_str(), "r") : File();
    if (!file)
    {
        send_result(false, "Loading screen not found", 404);
        return;
    }
    send_loading_file(file, "application/json");
    file.close();
}

void send_loading_assets()
{
    String name;
    if (!requested_loading_name(name))
    {
        send_result(false, "Loading screen not found", 404);
        return;
    }
    JsonDocument document;
    JsonArray assets = document["assets"].to<JsonArray>();
    File directory = LittleFS.open((String("/loading/") + name).c_str());
    if (!directory || !directory.isDirectory())
    {
        send_result(false, "Loading screen not found", 404);
        return;
    }
    for (File file = directory.openNextFile(); file;
         file = directory.openNextFile())
    {
        if (file.isDirectory()) continue;
        const String path = file.name();
        const int slash = path.lastIndexOf("/");
        const String asset = safe_loading_asset_name(
            slash >= 0 ? path.substring(slash + 1) : path);
        if (asset.length()) assets.add(asset);
    }
    directory.close();
    send_json(document);
}

void save_loading_project()
{
    if (!allow_project_write()) return;
    WebServer &server = active_control_panel->state().server;
    String name;
    const String json = server.arg("json");
    if (!requested_loading_name(name) || name.length() >= AppSettings::kLoadingScreenNameMax || !json.length() || json.length() > ProjectContract::MaxBytes)
    {
        send_result(false, "Invalid loading screen project", 400);
        return;
    }
    JsonDocument document;
    if (deserializeJson(document, json) || !ProjectContract::valid(document, true, json.length()))
    {
        send_result(false, "Invalid loading screen JSON", 400);
        return;
    }
    LittleFS.mkdir("/loading");
    LittleFS.mkdir((String("/loading/") + name).c_str());
    const String directory = String("/loading/") + name;
    if ((server.arg("create") == "1" && LittleFS.exists((directory + "/loading.json").c_str())) ||
        !ProjectContract::ready(document, directory))
    {
        send_result(false, "Project exists or a referenced asset is missing", 409);
        return;
    }
    if (!ControlPanelUpload::saveJson(
            String("/loading/") + name + "/loading.json", json))
    {
        send_result(false, "Could not save loading screen", 500);
        return;
    }
    send_result(true, "Loading screen saved");
}

void receive_loading_asset_upload()
{
    auto &state = active_control_panel->state();
    HTTPUpload &upload = state.server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        if (LittleFS.exists(kBatchIndex))
        {
            // Reject START before creating a project directory or temp file.
            state.loading_upload.reset();
            return;
        }
        String target;
        String project;
        const String name = safe_loading_asset_name(upload.filename);
        if (requested_loading_name(project) && name.length() && name == upload.filename)
        {
            LittleFS.mkdir("/loading");
            LittleFS.mkdir((String("/loading/") + project).c_str());
            const String directory = String("/loading/") + project;
            target = directory + "/" + name;
            if (name.startsWith("rev_"))
            {
                state.revision_upload_seen = true;
                state.revision_upload_ms = millis();
            }
            if ((state.server.arg("create") == "1" && LittleFS.exists((directory + "/loading.json").c_str())) ||
                (state.server.arg("fresh") == "1" && LittleFS.exists(target.c_str())))
                target.clear();
        }
        state.loading_upload.begin(target, ControlPanelUpload::Type::Png);
    }
    else
        state.loading_upload.receive(upload);
}

void finish_loading_asset_upload()
{
    if (!allow_project_write())
    {
        active_control_panel->state().loading_upload.reset();
        return;
    }
    const char *error = active_control_panel->state().loading_upload.finish();
    send_result(!error, error ? error : "Loading-screen asset saved", error ? 400 : 200);
}

void send_loading_asset()
{
    WebServer &server = active_control_panel->state().server;
    String name;
    const String asset = safe_loading_asset_name(server.arg("name"));
    if (!requested_loading_name(name) || !asset.length())
    {
        send_result(false, "Loading-screen asset not found", 404);
        return;
    }
    File file = LittleFS.open((String("/loading/") + name + "/" + asset).c_str(), "r");
    if (!file)
    {
        send_result(false, "Loading-screen asset not found", 404);
        return;
    }
    send_loading_file(file, "image/png");
    file.close();
}

void remove_loading_tree(const String &path)
{
    File directory = LittleFS.open(path.c_str());
    if (!directory || !directory.isDirectory()) return;
    for (File file = directory.openNextFile(); file;
         file = directory.openNextFile())
    {
        const String entry = file.name();
        const String child = path + "/" + entry.substring(entry.lastIndexOf("/") + 1);
        const bool subdir = file.isDirectory();
        file.close();
        if (subdir) remove_loading_tree(child);
        else LittleFS.remove(child.c_str());
    }
    directory.close();
    LittleFS.rmdir(path.c_str());
}

void delete_loading_project()
{
    if (!allow_project_write()) return;
    String name;
    if (!requested_loading_name(name) || !LittleFS.exists(
            (String("/loading/") + name + "/loading.json").c_str()))
    {
        send_result(false, "Loading screen not found", 404);
        return;
    }
    // Hide the entire directory before cleanup. Empty selection tells the
    // loader to choose the first remaining valid project, then legacy boot.
    const String source = String("/loading/") + name;
    const String retired = String("/.retired-loading-") + name;
    auto *events = active_control_panel->state().events;
    if (!events || LittleFS.exists(retired.c_str()) || !LittleFS.rename(source.c_str(), retired.c_str()))
    {
        send_result(false, "Could not retire loading screen", 409);
        return;
    }
    if (!events->moveLoadingSelection(name.c_str(), ""))
    {
        const bool restored = LittleFS.rename(retired.c_str(), source.c_str());
        send_result(false, restored ? "Selection unchanged" : "Could not restore loading screen", 500);
        return;
    }
    remove_loading_tree(retired);
    send_result(true, "Loading screen deleted");
}

void rename_loading_project()
{
    if (!allow_project_write()) return;
    WebServer &server = active_control_panel->state().server;
    const String from = safe_loading_name_impl(server.arg("name"));
    const String to = safe_loading_name_impl(server.arg("to"));
    const String source = String("/loading/") + from;
    const String destination = String("/loading/") + to;
    if (!from.length() || !to.length() || from == to ||
        !LittleFS.exists((source + "/loading.json").c_str()))
    {
        send_result(false, "Invalid loading screen name", 400);
        return;
    }
    if (LittleFS.exists(destination.c_str()) ||
        !LittleFS.rename(source.c_str(), destination.c_str()))
    {
        send_result(false, "Loading screen could not be renamed", 409);
        return;
    }
    auto *events = active_control_panel->state().events;
    if (!events || !events->moveLoadingSelection(from.c_str(), to.c_str()))
    {
        const bool restored = LittleFS.rename(destination.c_str(), source.c_str());
        send_result(false, restored ? "Selection unchanged" : "Could not restore loading screen", 500);
        return;
    }
    send_result(true, "Loading screen renamed");
}
} // namespace

void register_control_panel_loading_routes(WebServer &server)
{
    server.on("/api/loading/list", HTTP_GET, send_loading_list);
    server.on("/api/loading/project", HTTP_GET, send_loading_project);
    server.on("/api/loading/assets", HTTP_GET, send_loading_assets);
    server.on("/api/loading/project", HTTP_POST, save_loading_project);
    server.on("/api/loading/asset", HTTP_GET, send_loading_asset);
    server.on("/api/loading/asset/upload", HTTP_POST,
              finish_loading_asset_upload, receive_loading_asset_upload);
    server.on("/api/loading/delete", HTTP_POST, delete_loading_project);
    server.on("/api/loading/rename", HTTP_POST, rename_loading_project);
}

String safe_loading_name(const String &source)
{
    return safe_loading_name_impl(source);
}
