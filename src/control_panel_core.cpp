#include "runtime_metrics.h"
#include "control_panel.h"
#include <cstdlib>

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

void control_panel_queue_download_progress(ControlPanelService &panel,
    const char *message, uint8_t progress)
{
    auto &state = panel.state();
    if (state.progress_lock)
        xSemaphoreTake(state.progress_lock, portMAX_DELAY);
    strlcpy(
        state.progress_message, message ? message : "",
        sizeof(state.progress_message));
    state.progress_value = progress;
    state.progress_dirty = true;
    state.progress_hide_pending = false;
    if (state.progress_lock)
        xSemaphoreGive(state.progress_lock);
}

void control_panel_queue_download_hide(ControlPanelService &panel)
{
    auto &state = panel.state();
    if (state.progress_lock)
        xSemaphoreTake(state.progress_lock, portMAX_DELAY);
    state.progress_hide_pending = true;
    state.progress_dirty = false;
    if (state.progress_lock)
        xSemaphoreGive(state.progress_lock);
}

void send_json(ControlPanelService &panel, JsonDocument &document, int status)
{
    String response;
    serializeJson(document, response);
    panel.state().server.sendHeader("Cache-Control", "no-store");
    panel.state().server.send(status, "application/json", response);
}

void send_result(ControlPanelService &panel,
    bool ok, const char *message, int status)
{
    JsonDocument document;
    document["ok"] = ok;
    document["message"] = message;
    send_json(panel, document, status);
}

void send_control_page(ControlPanelService &panel)
{
    panel.state().server.sendHeader("Cache-Control", "private, no-cache");
    panel.state().server.sendHeader("ETag", kControlPanelETag);
    if (panel.state().server.header("If-None-Match") == kControlPanelETag)
    {
        panel.state().server.send(304, "text/html", "");
        return;
    }
    panel.state().server.sendHeader("Content-Encoding", "gzip");
    panel.state().server.send_P(
        200, "text/html",
        reinterpret_cast<PGM_P>(kControlPanelPageGzip),
        kControlPanelPageGzipLength);
}
static void deliver_download_progress(ControlPanelService::State &state)
{
    char message[64] = "";
    uint8_t progress = 0;
    bool dirty = false;
    bool hide = false;
    if (state.progress_lock)
        xSemaphoreTake(state.progress_lock, portMAX_DELAY);
    dirty = state.progress_dirty;
    hide = state.progress_hide_pending;
    if (dirty)
    {
        strlcpy(message, state.progress_message, sizeof(message));
        progress = state.progress_value;
        state.progress_dirty = false;
    }
    if (hide)
        state.progress_hide_pending = false;
    if (state.progress_lock)
        xSemaphoreGive(state.progress_lock);

    if (dirty && state.events)
        state.events->showControlPanelDownload(message, progress);
    if (hide && state.events)
        state.events->hideControlPanelDownload();
}
ControlPanelService::State &ControlPanelService::state()
{
    return *state_;
}

void ControlPanelService::begin(ControlPanelEventSink &events)
{
    if (!state_)
        state_ = new State();
    if (!state_->progress_lock)
        state_->progress_lock = xSemaphoreCreateMutex();
    state_->events = &events;
    state_->configuration_archive.begin(events);
#ifdef MACLOCK_LOCAL
    // Exercise normal route admission with the real reservation held,
    // without enabling a network provisioner or accessing any live media.
    if (std::getenv("MACLOCK_TEST_PROVISIONING"))
        state_->provisioning.start();
#endif
    register_control_panel_routes(*this);
}

static void discard_unfinished_uploads(ControlPanelService::State &state)
{
    state.authorized_upload = false;
    state.firmware_upload.reset();
    state.photo_upload.reset();
    state.clockface_upload.reset();
    state.loading_upload.reset();
    state.configuration_archive.cancelUpload();
    state.sound_library.cancelUpload();
    state.minivmac_upload.reset();
}

void ControlPanelService::tick(const WifiModeSnapshot &wifi)
{
    state_->maintenance.allowed(millis());
    deliver_download_progress(*state_);
    if (!wifi.enabled || !wifi.connected || wifi.portal_active)
    {
        if (state_->server_running || state_->mdns_running)
            stop();
        return;
    }

    if (!state_->server_running)
    {
        state_->server.begin();
        state_->server_running = true;
        state_->mdns_running = MDNS.begin("maclock");
        if (state_->mdns_running)
            MDNS.addService("http", "tcp", 80);
        Serial.printf(
            "[Control] http://%s/ or http://maclock.local/\n",
            wifi.ip_address);
    }
    runtime_metrics::Scope profile(runtime_metrics::Metric::HttpPoll);
    state_->server.handleClient();
    // Multipart callbacks are synchronous. A disconnected client may not
    // reach the final request handler.
    discard_unfinished_uploads(*state_);
}

void ControlPanelService::stop()
{
    if (!state_)
        return;
    state_->provisioning.cancel();
    discard_unfinished_uploads(*state_);
    if (state_->server_running)
    {
        state_->maintenance.lock();
        state_->server.stop();
        state_->server_running = false;
    }
    if (state_->mdns_running)
    {
        MDNS.end();
        state_->mdns_running = false;
    }
}

bool ControlPanelService::maintenanceAllowed() const
{
#ifdef MACLOCK_LOCAL
    // Desktop HTTP is restricted to the loopback interface.
    if (!std::getenv("MACLOCK_TEST_LOCK_PANEL")) return true;
#endif
    return state_ && state_->maintenance.allowed(millis());
}

void ControlPanelService::toggleMaintenance()
{
    if (!state_) return;
    if (state_->maintenance.allowed(millis()))
        state_->maintenance.lock();
    else
        state_->maintenance.unlock(millis());
}

bool ControlPanelService::running() const
{
    return state_ && state_->server_running;
}

bool ControlPanelService::backgroundNetworkActive() const
{
    return state_ && state_->provisioning.active();
}
