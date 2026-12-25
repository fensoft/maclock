#pragma once

#include <WebServer.h>

// Multipart END completes the file, not the HTTP request. Keep the staging
// tree and the audio handoff together until the request commits or aborts.
template<class Sink, class Parser>
class ArchiveUpload
{
public:
    Parser restore;
    String error;

    void start(Sink &events, uint8_t parts, bool preview)
    {
        cancel();
        error.clear();
        if (!events.beginControlPanelNetworkTransfer())
        {
            error = "Transfer busy - try again";
            return;
        }
        owner_ = &events;
        phase_ = Phase::Receiving;
        if (!restore.begin(parts, preview))
            parserFailed();
    }

    void receive(const HTTPUpload &upload)
    {
        if (!owner_) return;
        if (upload.status == UPLOAD_FILE_ABORTED)
        {
            error = "Backup upload was cancelled";
            cancel();
            return;
        }
        if (phase_ != Phase::Receiving) return;
        if (upload.status == UPLOAD_FILE_WRITE)
        {
            if (!restore.feed(upload.buf, upload.currentSize)) parserFailed();
        }
        else if (upload.status == UPLOAD_FILE_END)
        {
            if (restore.finish()) phase_ = Phase::Ready;
            else parserFailed();
        }
    }

    bool ready() const { return owner_ && phase_ == Phase::Ready; }

    void cancel()
    {
        if (!owner_) return;
        Sink *owner = owner_;
        owner_ = nullptr;
        phase_ = Phase::Idle;
        restore.abort();
        owner->endControlPanelNetworkTransfer();
    }

private:
    enum class Phase : uint8_t { Idle, Receiving, Ready };
    Phase phase_ = Phase::Idle;
    Sink *owner_ = nullptr;

    void parserFailed()
    {
        error = restore.error();
        cancel();
    }
};
