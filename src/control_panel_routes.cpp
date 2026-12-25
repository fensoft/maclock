#include "control_panel_internal.h"
#include "runtime_metrics.h"
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
#include <esp_heap_caps.h>
#endif
#include "control_panel_runtime.inc"

#define g_events (active_control_panel->state().events)
#define g_server (active_control_panel->state().server)
#define g_routes_ready (active_control_panel->state().routes_ready)
#define g_sound_library (active_control_panel->state().sound_library)
#define g_configuration_archive (active_control_panel->state().configuration_archive)

// Gate the first multipart callback, not just the final HTTP response.
// An admitted transfer can finish if the window closes during the request.
void maintenance_route(WebServer &server, const char *path, HTTPMethod method,
                       std::function<void()> handler, std::function<void()> upload)
{
    auto finish = [handler, multipart = bool(upload)] {
        const bool allowed = multipart ? active_control_panel->state().authorized_upload
                                       : active_control_panel->maintenanceAllowed();
        if (!allowed)
            control_panel_send_result(false, "Unlock Web access on Maclock: System > Wi-Fi", 403);
        else
            handler();
    };
    if (!upload)
        server.on(path, method, finish);
    else
        server.on(path, method, finish, [upload, &server] {
            auto &state = active_control_panel->state();
            if (server.upload().status == UPLOAD_FILE_START)
                state.authorized_upload = active_control_panel->maintenanceAllowed();
            if (state.authorized_upload)
                upload();
        });
}

void register_control_panel_routes()
{
    if (g_routes_ready) return;
    const char *headers[] = {"If-None-Match"};
    g_server.collectHeaders(headers, 1);
    g_server.on("/", HTTP_GET, send_control_page);
    g_server.on("/api/diagnostics/runtime", HTTP_GET, send_runtime_metrics);
    register_control_panel_settings_routes(g_server);
    register_control_panel_clockface_routes(g_server);
    register_control_panel_loading_routes(g_server);
    register_control_panel_screensaver_routes(g_server);
    register_control_panel_minivmac_routes(g_server);
    register_control_panel_update_routes(g_server);
    maintenance_route(g_server, "/api/configuration/export", HTTP_GET, []() { g_configuration_archive.sendExport(g_server); });
    // A separate read-only endpoint fails closed against older firmware.
    auto archive_route = [](const char *path, bool preview) {
        maintenance_route(g_server, path, HTTP_POST, [] {
            if (active_control_panel->backgroundNetworkActive())
                control_panel_send_result(false, "Wait for emulator downloads to finish", 409);
            else
                g_configuration_archive.finishUpload(g_server);
        }, [preview] {
            if (!active_control_panel->backgroundNetworkActive())
                g_configuration_archive.receiveUpload(g_server, preview);
        });
    };
    archive_route("/api/configuration/import", false);
    archive_route("/api/configuration/preview", true);
    g_server.on("/api/sound/upload", HTTP_POST, []() { g_sound_library.finishUpload(g_server); }, []() { g_sound_library.receiveUpload(g_server); });
    g_server.on("/api/sound/import", HTTP_POST, []() { if (!g_events) { control_panel_send_result(false, "Control service is unavailable", 503); return; } g_sound_library.importFromUrl(g_server, *g_events); });
    g_server.on("/api/sound/myinstants/search", HTTP_POST, []() { if (!g_events) { control_panel_send_result(false, "Control service is unavailable", 503); return; } g_sound_library.searchMyInstants(g_server, *g_events); });
    g_server.on("/api/sound/delete", HTTP_POST, []() { if (!g_events) { control_panel_send_result(false, "Control service is unavailable", 503); return; } g_sound_library.remove(g_server, *g_events); });
    g_server.onNotFound([]() { control_panel_send_result(false, "Control-panel route not found", 404); });
    g_routes_ready = true;
}
