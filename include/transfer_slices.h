#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include "control_panel.h"
#include "transfer_writer.h"
#ifndef MACLOCK_LOCAL
#include <lwip/sockets.h>
#include <errno.h>
#endif

// Synchronous Arduino WebServer owns the socket until the route returns.
// Yield between bounded chunks, never re-enter the HTTP handler or tick().
class TransferSlices
{
public:
    TransferSlices(WebServer &server, ControlPanelEventSink &events)
        : server_(server), events_(events), last_(millis()) {}

    bool checkpoint()
    {
        const uint32_t now = millis();
        if (now - last_ < 16) return true;
        last_ = now;
        events_.serviceTransferSlice(now);
#ifndef MACLOCK_LOCAL
        return server_.client().connected();
#else
        return true;
#endif
    }

    bool sendData(const uint8_t *bytes, size_t remaining)
    {
        auto write = [this](const uint8_t *data, size_t count) -> int {
#ifdef MACLOCK_LOCAL
            server_.sendContent(reinterpret_cast<const char *>(data), count);
            return int(count);
#else
            // Station HTTP only. WebServer already sent a fixed Content-Length;
            // its blocking sendContent() cannot report short socket writes.
            const int sent = lwip_send(server_.client().fd(), data, count, MSG_DONTWAIT);
            if (sent < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR))
                return 0;
            return sent > 0 ? sent : -1;
#endif
        };
        return transferBytes(bytes, remaining, write, [this]{ return checkpoint(); },
                             []{ return millis(); }, []{ delay(1); });
    }

private:
    WebServer &server_;
    ControlPanelEventSink &events_;
    uint32_t last_;
};
