#include "archive_upload.h"
#include <cassert>

struct Sink
{
    int starts = 0, releases = 0;
    bool busy = false;
    bool beginControlPanelNetworkTransfer()
    {
        if (busy) return false;
        assert(starts == releases);
        ++starts;
        return true;
    }
    void endControlPanelNetworkTransfer() { ++releases; assert(releases == starts); }
};

struct Parser
{
    int aborts = 0, writes = 0;
    bool fail = false;
    bool begin(uint8_t parts, bool) { return parts != 0; }
    bool feed(const uint8_t *, size_t) { ++writes; return !fail; }
    bool finish() { return !fail; }
    String error() const { return "parse failed"; }
    void abort() { ++aborts; }
};

int main()
{
    Sink a, b;
    ArchiveUpload<Sink, Parser> transfer;
    auto send = [&](HTTPUploadStatus status) {
        HTTPUpload part;
        part.status = status;
        transfer.receive(part);
    };
    auto finish = [&]() {
        const bool commit = transfer.ready();
        transfer.cancel();
        return commit;
    };

    transfer.start(a, 1, false);
    send(UPLOAD_FILE_WRITE);
    send(UPLOAD_FILE_ABORTED); // no final callback
    assert(a.starts == 1 && a.releases == 1 && transfer.restore.writes == 1);
    transfer.start(a, 1, false);
    transfer.start(b, 1, true); // repeated START releases the original owner
    assert(a.releases == 2 && b.starts == 1 && !b.releases);
    transfer.cancel(); // service stop
    transfer.cancel();
    assert(b.releases == 1 && !finish());

    transfer.start(a, 0, false);
    transfer.restore.fail = true;
    transfer.start(a, 1, false);
    send(UPLOAD_FILE_WRITE);
    assert(!finish() && transfer.error == "parse failed");
    transfer.start(a, 1, false);
    send(UPLOAD_FILE_END);
    assert(!finish() && a.releases == 5);
    transfer.restore.fail = false;
    transfer.start(a, 1, false);
    send(UPLOAD_FILE_END);
    assert(transfer.ready() && a.releases == 5);
    send(UPLOAD_FILE_ABORTED);
    assert(!finish() && a.releases == 6);

    transfer.start(a, 1, false);
    send(UPLOAD_FILE_WRITE);
    send(UPLOAD_FILE_END);
    assert(finish() && !finish()); // late duplicate final callback
    a.busy = true;
    transfer.start(a, 1, false);
    assert(!finish() && a.starts == 7 && a.releases == 7);
    assert(transfer.restore.aborts == a.releases + b.releases);
}
