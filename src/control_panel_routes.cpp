#include "control_panel_internal.h"
#include "runtime_metrics.h"
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
#include <esp_heap_caps.h>
#endif
#include "control_panel_runtime.inc"

// Gate the first multipart callback, not just the final HTTP response.
// An admitted transfer can finish if the window closes during the request.
void maintenance_route(ControlPanelService &panel, const char *path, HTTPMethod method,
                       std::function<void()> handler, std::function<void()> upload)
{
    auto &server = panel.state().server;
    auto finish = [&panel, handler, multipart = bool(upload)] {
        const bool allowed = multipart ? panel.state().authorized_upload
                                       : panel.maintenanceAllowed();
        if (!allowed)
            send_result(panel, false, "Unlock Web access on Maclock: System > Wi-Fi", 403);
        else
            handler();
    };
    if (!upload)
        server.on(path, method, finish);
    else
        server.on(path, method, finish, [&panel, upload, &server] {
            auto &state = panel.state();
            if (server.upload().status == UPLOAD_FILE_START)
                state.authorized_upload = panel.maintenanceAllowed();
            if (state.authorized_upload)
                upload();
        });
}

void register_control_panel_routes(ControlPanelService &panel)
{
    auto &state = panel.state();
    if (state.routes_ready) return;
    const char *headers[] = {"If-None-Match", "X-Maclock-Remote"};
    state.server.collectHeaders(headers, 2);
    state.server.on("/", HTTP_GET, panel_handler<send_control_page>(panel));
    state.server.on("/api/diagnostics/runtime", HTTP_GET, panel_handler<send_runtime_metrics>(panel));
    register_control_panel_settings_routes(panel);
    register_control_panel_clockface_routes(panel);
    register_control_panel_loading_routes(panel);
    register_control_panel_screensaver_routes(panel);
    register_control_panel_minivmac_routes(panel);
    register_control_panel_update_routes(panel);
    maintenance_route(panel, "/api/configuration/export", HTTP_GET, [&state] {
        state.configuration_archive.sendExport(state.server);
    });
    // A separate read-only endpoint fails closed against older firmware.
    auto archive_route = [&panel, &state](const char *path, bool preview) {
        maintenance_route(panel, path, HTTP_POST, [&panel, &state] {
            if (panel.backgroundNetworkActive())
                send_result(panel, false, "Wait for emulator downloads to finish", 409);
            else
                state.configuration_archive.finishUpload(state.server);
        }, [&panel, &state, preview] {
            if (!panel.backgroundNetworkActive())
                state.configuration_archive.receiveUpload(state.server, preview);
        });
    };
    archive_route("/api/configuration/import", false);
    archive_route("/api/configuration/preview", true);
    state.server.on("/api/sound/upload", HTTP_POST,
        [&state] { state.sound_library.finishUpload(state.server); },
        [&state] { state.sound_library.receiveUpload(state.server); });
    auto sound_route = [&panel, &state](const char *path, auto action) {
        state.server.on(path, HTTP_POST, [&panel, &state, action] {
            if (!state.events)
                return send_result(panel, false, "Control service is unavailable", 503);
            (state.sound_library.*action)(state.server, *state.events);
        });
    };
    sound_route("/api/sound/import", &ControlPanelSoundLibrary::importFromUrl);
    sound_route("/api/sound/myinstants/search", &ControlPanelSoundLibrary::searchMyInstants);
    sound_route("/api/sound/delete", &ControlPanelSoundLibrary::remove);
    state.server.onNotFound([&panel]() { send_result(panel, false, "Control-panel route not found", 404); });
    state.routes_ready = true;
}
