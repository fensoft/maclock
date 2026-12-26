#include "maclock_app.h"
#include "display_service.h"
#include "control_panel_internal.h"
#include "transfer_slices.h"
#include <esp_heap_caps.h>
#include <cstring>

namespace
{
constexpr int width = 304, height = 224;
constexpr size_t frameBytes = width * height * sizeof(uint16_t);

int coordinate(const String &raw, int limit)
{
    if (!raw.length() || raw.length() > 3) return -1;
    int result = 0;
    for (char c : raw)
    {
        if (c < '0' || c > '9') return -1;
        result = result * 10 + c - '0';
    }
    return result < limit ? result : -1;
}
}

void DisplayService::copyFrame(const lv_area_t &area, const uint16_t *pixels)
{
    if (!mirror_ || area.x1 < 0 || area.y1 < 0 || area.x2 >= width || area.y2 >= height ||
        area.x1 > area.x2 || area.y1 > area.y2) return;
    const size_t count = area.x2 - area.x1 + 1;
    for (int y = area.y1; y <= area.y2; ++y)
    {
        memcpy(mirror_ + y * width + area.x1, pixels, count * sizeof(uint16_t));
        pixels += count;
    }
    if (lv_display_flush_is_last(display_)) frame_ready_ = true;
}

void DisplayService::expireMirror(uint32_t now, bool allowed)
{
    if (mirror_ && (!allowed || now - mirror_time_ > 5000))
    {
        heap_caps_free(mirror_);
        mirror_ = nullptr;
        frame_ready_ = false;
        remote_control_ = MirrorControl::None;
        remote_phase_ = 0;
        remote_press_ = false;
    }
}

void DisplayService::registerMirror(MaclockApp &owner)
{
    auto &panel = owner.controlPanel();
    auto &server = panel.state().server;
    maintenance_route(panel, "/api/plus/mirror", HTTP_GET, [this, &owner, &server, &panel] {
        server.sendHeader("Cache-Control", "no-store");
        if (!owner.mirrorAllowed()) return send_result(panel, false, "Unavailable", 409);
        mirror_time_ = millis();
        if (!mirror_)
        {
            mirror_ = static_cast<uint16_t *>(heap_caps_calloc(width * height,
                sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
            if (!mirror_) return send_result(panel, false, "No frame buffer", 503);
            lv_obj_invalidate(lv_screen_active());
        }
        if (!frame_ready_) return server.send(202, "text/plain", "Pending");
        server.setContentLength(frameBytes);
        server.send(200, "application/octet-stream", "");
        TransferSlices transfer(server, owner);
        if (!transfer.sendData(reinterpret_cast<const uint8_t *>(mirror_), frameBytes))
        {
#ifndef MACLOCK_LOCAL
            server.client().stop();
#endif
        }
    });
    auto acceptInput = [this, &owner, &server, &panel]() {
        if (server.header("X-Maclock-Remote") != "1")
        {
            send_result(panel, false, "Missing input header", 403);
            return false;
        }
        if (!owner.mirrorAllowed() || !frame_ready_ || physical_down_ || remote_phase_ ||
            remote_control_ != MirrorControl::None || millis() - mirror_time_ > 2000)
        {
            send_result(panel, false, "Refresh display first", 409);
            return false;
        }
        return true;
    };
    maintenance_route(panel, "/api/plus/control", HTTP_POST, [this, &owner, &server, &panel, acceptInput] {
        if (!acceptInput()) return;
        const String command = server.arg("command");
        MirrorControl control;
        if (command == "touch") control = MirrorControl::Touch;
        else if (command == "alarm") control = MirrorControl::Alarm;
        else if (command == "clock") control = MirrorControl::Clock;
        else if (command == "left") control = MirrorControl::Left;
        else if (command == "right") control = MirrorControl::Right;
        else return send_result(panel, false, "Unknown control", 400);
        if (!owner.mirrorControlAllowed(control))
            return send_result(panel, false, "Control unavailable on this screen", 409);
        remote_control_ = control;
        send_result(panel, true, "OK");
    });
    maintenance_route(panel, "/api/plus/tap", HTTP_POST, [this, &server, &panel, acceptInput] {
        if (!acceptInput()) return;
        const int x = coordinate(server.arg("x"), width), y = coordinate(server.arg("y"), height);
        if (x < 0 || y < 0) return send_result(panel, false, "Outside display", 400);
        remote_point_ = {x, y};
        remote_time_ = millis();
        remote_phase_ = 1;
        send_result(panel, true, "OK");
    });
}
