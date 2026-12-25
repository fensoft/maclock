#pragma once

#include <WebServer.h>

// The SDK finalizer selects the partition for the next boot. Never call it
// from a file END event: the surrounding request may still be cancelled.
template<class Sink>
class FirmwareUpload
{
public:
    void reset()
    {
        if (owner_) owner_->abortControlFirmwareUpload();
        owner_ = nullptr;
        bytes_ = 0;
        ended_ = false;
        error_ = nullptr;
    }

    void receive(Sink &events, const HTTPUpload &part)
    {
        if (part.status == UPLOAD_FILE_START)
        {
            reset();
            if (events.beginControlFirmwareUpload(part.filename.c_str()))
                owner_ = &events;
            else
                error_ = "Firmware upload could not be started";
            return;
        }
        if (!owner_) return;
        if (part.status == UPLOAD_FILE_ABORTED)
            return fail("Firmware upload was cancelled");
        if (ended_)
            return fail("Unexpected firmware upload data");
        if (part.status == UPLOAD_FILE_WRITE)
        {
            if (!owner_->writeControlFirmwareUpload(part.buf, part.currentSize))
                return fail("Firmware upload failed while writing");
            bytes_ += part.currentSize;
        }
        else if (part.status == UPLOAD_FILE_END)
        {
            if (bytes_ != part.totalSize)
                return fail("Incomplete firmware upload");
            ended_ = true;
        }
    }

    const char *finish()
    {
        const char *error = error_;
        if (!error && (!owner_ || !ended_))
            error = "No complete firmware was uploaded";
        if (!error)
        {
            if (owner_->finishControlFirmwareUpload())
                owner_ = nullptr;
            else
                error = "Firmware validation failed";
        }
        reset();
        return error;
    }

private:
    void fail(const char *error)
    {
        reset();
        error_ = error;
    }

    Sink *owner_ = nullptr;
    size_t bytes_ = 0;
    bool ended_ = false;
    const char *error_ = nullptr;
};
