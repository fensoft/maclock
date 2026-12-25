#pragma once

#include <WebServer.h>

#include "control_panel.h"

class ConfigurationArchive
{
public:
    struct State;

    static bool recoveryPending();
    static bool recover(ControlPanelEventSink &events);
    void cancelUpload();
    void begin(ControlPanelEventSink &events);
    void sendExport(WebServer &server);
    void receiveUpload(WebServer &server, bool preview = false);
    void finishUpload(WebServer &server);

private:
    State *state_ = nullptr;
};
