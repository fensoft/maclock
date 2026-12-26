#include "control_panel.h"
#include "update_policy.h"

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

static const char *update_stage_name(UpdateStage stage)
{
    switch (stage)
    {
    case UpdateStage::Idle:
        return "idle";
    case UpdateStage::Checking:
        return "checking";
    case UpdateStage::UpToDate:
        return "upToDate";
    case UpdateStage::Available:
        return "available";
    case UpdateStage::DownloadingAssets:
        return "downloadingAssets";
    case UpdateStage::InstallingAssets:
        return "installingAssets";
    case UpdateStage::DownloadingFirmware:
        return "downloadingFirmware";
    case UpdateStage::UploadingFirmware:
        return "uploadingFirmware";
    case UpdateStage::ReadyToReboot:
        return "readyToReboot";
    case UpdateStage::Error:
        return "error";
    case UpdateStage::Unsupported:
        return "unsupported";
    }
    return "idle";
}

static void append_update_json_impl(
    JsonObject update, const UpdateSnapshot &snapshot, bool compact = false)
{
    update["stage"] = update_stage_name(snapshot.stage);
    update["supported"] = snapshot.supported;
    update["busy"] = snapshot.busy;
    update["available"] = snapshot.update_available;
    update["prompt"] = snapshot.prompt_pending;
    update["rebootRequired"] = snapshot.reboot_required;
    update["progress"] = snapshot.progress;
    update["changedAssets"] = snapshot.changed_assets;
    update["projectConflicts"] = snapshot.project_conflicts;
    update["acceptsBin"] = update_detail::allows_legacy_bin(snapshot.current_version);
    update["currentVersion"] = snapshot.current_version;
    update["assetVersion"] = snapshot.asset_version;
    update["latestVersion"] = snapshot.latest_version;
    update["releaseUrl"] = snapshot.release_url;
    // Cache validator only; OTA integrity is verified separately.
    uint32_t key = 2166136261u;
    for (const char *p = snapshot.release_notes; *p; ++p)
        key = (key ^ static_cast<uint8_t>(*p)) * 16777619u;
    update["notesKey"] = key;
    if (!compact) update["releaseNotes"] = snapshot.release_notes;
    update["message"] = snapshot.message;
}
static void send_update_status(ControlPanelService &panel)
{
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service is unavailable", 503);
        return;
    }
    const ControlPanelSnapshot snapshot =
        panel.state().events->controlPanelSnapshot();
    JsonDocument document;
    append_update_json_impl(
        document["update"].to<JsonObject>(), snapshot.update);
    send_json(panel, document);
}

static void request_update_check(ControlPanelService &panel)
{
    const bool requested =
        panel.state().events && panel.state().events->requestControlUpdateCheck();
    send_result(panel,
        requested,
        requested ? "Update check requested"
                  : "Update check could not be started",
        requested ? 202 : 409);
}

static void request_update_install(ControlPanelService &panel)
{
    const bool requested =
        panel.state().events && panel.state().events->requestControlUpdateInstall();
    send_result(panel,
        requested,
        requested ? "Update installation started"
                  : "Update installation could not be started",
        requested ? 202 : 409);
}

static void dismiss_update(ControlPanelService &panel)
{
    const String action = panel.state().server.arg("action");
    if (!panel.state().events ||
        (action != "later" && action != "ignore"))
    {
        send_result(panel, false, "Invalid update dismissal", 400);
        return;
    }
    panel.state().events->dismissControlUpdate(action == "ignore");
    send_result(panel, true, "Update notification dismissed");
}

static void receive_firmware_upload(ControlPanelService &panel)
{
    auto &state = panel.state();
    if (state.events)
        state.firmware_upload.receive(*state.events, state.server.upload());
}

static void finish_firmware_upload(ControlPanelService &panel)
{
    const char *error = panel.state().firmware_upload.finish();
    send_result(panel, !error, error ? error : "Firmware uploaded; reboot to finish",
                error ? 400 : 201);
}

static void reboot_after_update(ControlPanelService &panel)
{
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service is unavailable", 503);
        return;
    }
    panel.state().server.send(
        200, "application/json",
        "{\"ok\":true,\"message\":\"Rebooting Maclock\"}");
    delay(100);
    panel.state().events->rebootAfterControlUpdate();
}

void register_control_panel_update_routes_impl(ControlPanelService &panel)
{
    auto &server = panel.state().server;
    server.on("/api/update/status", HTTP_GET, panel_handler<send_update_status>(panel));
    server.on("/api/update/check", HTTP_POST, panel_handler<request_update_check>(panel));
    maintenance_route(panel, "/api/update/install", HTTP_POST, panel_handler<request_update_install>(panel));
    server.on("/api/update/dismiss", HTTP_POST, panel_handler<dismiss_update>(panel));
    maintenance_route(panel, "/api/update/reboot", HTTP_POST, panel_handler<reboot_after_update>(panel));
    maintenance_route(panel, "/api/update/firmware", HTTP_POST, panel_handler<finish_firmware_upload>(panel), panel_handler<receive_firmware_upload>(panel));
}
} // namespace

void append_update_json(JsonObject update, const UpdateSnapshot &snapshot, bool compact)
{
    append_update_json_impl(update, snapshot, compact);
}

void register_control_panel_update_routes(ControlPanelService &panel)
{
    register_control_panel_update_routes_impl(panel);
}
