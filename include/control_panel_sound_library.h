#pragma once

#include <ArduinoJson.h>
#include <FS.h>
#include <WebServer.h>

#include "control_panel.h"
#include "control_panel_upload.h"

class ControlPanelSoundLibrary
{
public:
    void appendSnapshot(
        JsonArray sounds,
        const ControlPanelSnapshot &snapshot) const;
    void receiveUpload(WebServer &server);
    void finishUpload(WebServer &server);
    void importFromUrl(
        WebServer &server, ControlPanelEventSink &events);
    void searchMyInstants(
        WebServer &server, ControlPanelEventSink &events);
    void remove(WebServer &server, ControlPanelEventSink &events);

    void cancelUpload()
    {
        upload_.reset();
        upload_path_.clear();
    }

private:
    ControlPanelUpload upload_;
    String upload_path_;
};
