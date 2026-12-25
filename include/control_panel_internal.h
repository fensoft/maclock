#pragma once

#include "control_panel.h"
#include "maintenance_access.h"
#include "media_provision.h"
#include "firmware_upload.h"
#include "update_transaction.h"
#include <functional>

#include <atomic>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include "configuration_archive.h"
#include "control_panel_sound_library.h"
#include "control_panel_upload.h"

struct ControlPanelService::State
{
    ControlPanelEventSink *events = nullptr;
    WebServer server{80};
    MaintenanceAccess maintenance;
    bool revision_upload_seen = false;
    uint32_t revision_upload_ms = 0;
    bool authorized_upload = false;
    bool routes_ready = false;
    bool server_running = false;
    bool mdns_running = false;
    FirmwareUpload<ControlPanelEventSink> firmware_upload;
    ConfigurationArchive configuration_archive;
    ControlPanelSoundLibrary sound_library;
    ControlPanelUpload minivmac_upload;
    media_provision::Session provisioning;
    SemaphoreHandle_t progress_lock = nullptr;
    char progress_message[64] = "";
    uint8_t progress_value = 0;
    bool progress_dirty = false;
    bool progress_hide_pending = false;
    ControlPanelUpload photo_upload;
    ControlPanelUpload clockface_upload;
    ControlPanelUpload loading_upload;
};

void send_json(ControlPanelService &panel, JsonDocument &document, int status = 200);
void send_result(ControlPanelService &panel, bool ok, const char *message, int status = 200);
void control_panel_queue_download_progress(ControlPanelService &panel, const char *message, uint8_t progress);
void control_panel_queue_download_hide(ControlPanelService &panel);

// Do not accept a save that the already-staged update could overwrite.
// Status, exports, reads and the reboot route must remain available.
inline bool allow_project_write(ControlPanelService &panel)
{
    if (!LittleFS.exists(kBatchIndex)) return true;
    send_result(panel, false, kProjectUpdatePending, 409);
    return false;
}

// Routes live in the service-owned server. Capture only that service,
// never the stack frame used during route registration.
template<void (*Handler)(ControlPanelService &)>
auto panel_handler(ControlPanelService &panel)
{
    return [&panel] { Handler(panel); };
}

void send_control_page(ControlPanelService &panel);
void register_control_panel_routes(ControlPanelService &panel);
void maintenance_route(ControlPanelService &panel, const char *path, HTTPMethod method,
                       std::function<void()> handler, std::function<void()> upload = {});
void register_control_panel_settings_routes(ControlPanelService &panel);
String safe_clockface_name(const String &source);
String safe_loading_name(const String &source);
void register_control_panel_clockface_routes(ControlPanelService &panel);
void register_control_panel_loading_routes(ControlPanelService &panel);
void register_control_panel_screensaver_routes(ControlPanelService &panel);
void register_control_panel_minivmac_routes(ControlPanelService &panel);
void register_control_panel_update_routes(ControlPanelService &panel);
void append_update_json(JsonObject update, const UpdateSnapshot &snapshot, bool compact = false);
