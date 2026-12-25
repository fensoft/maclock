#include "../include/update_admission.h"
#include "../include/firmware_upload.h"
// Exercise the device-side upload state machine with a deterministic SDK writer.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <Arduino.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

constexpr size_t kFirmwarePrefixSize = 8;
constexpr size_t kAppSlotSize = 64;
constexpr int UPDATE_SIZE_UNKNOWN = -1, U_FLASH = 0;
enum class UpdateStage { Idle, UploadingFirmware, Error, ReadyToReboot };

struct UpdateService
{
    struct State
    {
        struct Snapshot
        {
            UpdateStage stage = UpdateStage::Idle;
            bool busy = false, reboot_required = false;
            bool assets_only = true, prompt_pending = true;
            int progress = 88;
            uint16_t changed_assets = 8, project_conflicts = 2;
            char message[160] = {};
        } snapshot;
        UpdateAdmission admission;
        bool recovery_ok = true, pending_verify = false;
        uint32_t manual_generation = 0;
        bool manual_upload = false, manual_update_started = false;
        size_t manual_written = 0, manual_prefix_length = 0;
        uint8_t manual_prefix[kFirmwarePrefixSize] = {};
    } state;
    State *state_ = &state;
    State::Snapshot snapshot() { return state.snapshot; }
    bool beginManualFirmware(const char *);
    bool writeManualFirmware(const uint8_t *, size_t);
    bool finishManualFirmware();
    void abortManualFirmware();
    bool reboot();
};

#define portENTER_CRITICAL(lock) ((void)0)
#define portEXIT_CRITICAL(lock) ((void)0)
void delay(uint32_t) {}
struct { void restart() { assert(false); } } ESP;
void copy_text(char *dst, size_t size, const String &text)
{
    text.toCharArray(dst, size);
}
void set_error(UpdateService::State &state, const String &error)
{
    state.snapshot.stage = UpdateStage::Error;
    state.snapshot.busy = false;
    copy_text(state.snapshot.message, sizeof(state.snapshot.message), error);
}
bool validate_ota_partitions(size_t, String &) { return true; }
bool validate_firmware_prefix(const uint8_t *p, size_t size, String &error)
{
    error = "Bad test header";
    return size == kFirmwarePrefixSize && p[0] == 0xe9;
}
struct FakeUpdate
{
    bool running = false, fail_begin = false, fail_end = false, sdk_closed = false;
    unsigned writes = 0, short_write = 0, aborts = 0;
    bool begin(int, int) { running = !fail_begin; return running; }
    bool isRunning() { return running; }
    size_t write(uint8_t *, size_t length)
    {
        assert(running);
        return ++writes == short_write ? length - 1 : length;
    }
    bool end(bool)
    {
        assert(running);
        if (fail_end)
        {
            if (sdk_closed) running = false;
            return false;
        }
        running = false;
        return true;
    }
    void abort() { assert(running); running = false; ++aborts; }
    const char *errorString() { return "SDK failure"; }
} Update;

#define MACLOCK_UPDATE_COMBINED_SOURCE
#include "../src/update_manual_upload.cpp"

static uint8_t firmware[kAppSlotSize + 1] = {0xe9};

static void retry(UpdateService &service, unsigned expected_aborts)
{
    const auto &state = service.state;
    assert(!state.snapshot.busy && !state.snapshot.reboot_required);
    assert(!state.manual_upload && !state.manual_update_started);
    assert(state.manual_written == 0 && state.manual_prefix_length == 0);
    assert(state.snapshot.stage == UpdateStage::Error && state.snapshot.message[0]);
    const String error = state.snapshot.message;
    service.abortManualFirmware();
    assert(error == state.snapshot.message);
    assert(!Update.running && Update.aborts == expected_aborts);

    Update = {};
    assert(service.beginManualFirmware("retry.bin"));
    assert(service.writeManualFirmware(firmware, 3));
    assert(service.writeManualFirmware(firmware + 3, 10));
    assert(service.finishManualFirmware());
    assert(!state.snapshot.busy && state.snapshot.reboot_required);
    assert(!state.manual_upload && !state.manual_update_started);
    assert(state.manual_written == 0 && state.manual_prefix_length == 0);
    assert(!Update.running && !Update.aborts);
}

static void test_http_commit()
{
    struct Sink {
        UpdateService service;
        bool beginControlFirmwareUpload(const char *name) { return service.beginManualFirmware(name); }
        bool writeControlFirmwareUpload(const uint8_t *p, size_t n) { return service.writeManualFirmware(p, n); }
        bool finishControlFirmwareUpload() { return service.finishManualFirmware(); }
        void abortControlFirmwareUpload() { service.abortManualFirmware(); }
    } sink;
    FirmwareUpload<Sink> transfer;
    HTTPUpload part;
    part.filename = "fixture.bin";
    part.buf = firmware;
    part.currentSize = 16;
    auto send = [&](HTTPUploadStatus status) {
        part.status = status;
        transfer.receive(sink, part);
    };
    for (int scenario = 0; scenario < 5; ++scenario)
    {
        Update = {};
        send(UPLOAD_FILE_START);
        send(UPLOAD_FILE_WRITE);
        part.totalSize = scenario == 2 ? 17 : 16;
        if (scenario != 1) send(UPLOAD_FILE_END);
        assert(!sink.service.snapshot().reboot_required);
        if (scenario == 0) send(UPLOAD_FILE_ABORTED);
        if (scenario == 3) transfer.reset(); // server stop
        if (scenario == 4) Update.fail_end = true;
        assert(transfer.finish());
        assert(transfer.finish()); // no stale success
        assert(!Update.running && Update.aborts == 1);
        assert(!sink.service.snapshot().busy && !sink.service.snapshot().reboot_required);
    }
    Update = {};
    send(UPLOAD_FILE_START);
    send(UPLOAD_FILE_WRITE);
    send(UPLOAD_FILE_START);
    assert(Update.aborts == 1);
    send(UPLOAD_FILE_WRITE);
    send(UPLOAD_FILE_END);
    assert(Update.running && !sink.service.snapshot().reboot_required);
    assert(!transfer.finish() && sink.service.snapshot().reboot_required);
    assert(transfer.finish() && Update.aborts == 1);
}

int main()
{
    test_http_commit();
    UpdateService blocked;
    blocked.state.pending_verify = true;
    assert(!blocked.beginManualFirmware("test.bin"));
    blocked.state.pending_verify = false;
    blocked.state.recovery_ok = false;
    assert(!blocked.beginManualFirmware("test.bin"));
    for (size_t length : {size_t(0), size_t(1), kFirmwarePrefixSize - 1, kFirmwarePrefixSize})
    {
        UpdateService service;
        Update = {};
        assert(service.beginManualFirmware("test.bin"));
        const auto started = service.snapshot();
        assert(!started.changed_assets && !started.project_conflicts);
        assert(started.busy && !started.assets_only && !started.prompt_pending);
        assert(started.stage == UpdateStage::UploadingFirmware && started.progress == 0);
        assert(!strcmp(started.message, "Uploading firmware"));
        if (length) assert(service.writeManualFirmware(firmware, length));
        assert(!service.finishManualFirmware());
        retry(service, length == kFirmwarePrefixSize ? 1 : 0);
    }
    for (unsigned scenario = 0; scenario < 8; ++scenario)
    {
        UpdateService service;
        Update = {};
        assert(service.beginManualFirmware("test.bin"));
        const auto started = service.snapshot();
        assert(!started.changed_assets && !started.project_conflicts);
        assert(started.busy && !started.assets_only && !started.prompt_pending);
        assert(started.stage == UpdateStage::UploadingFirmware && started.progress == 0);
        assert(!strcmp(started.message, "Uploading firmware"));
        if (scenario < 2)
        {
            Update.short_write = scenario + 1;
            assert(!service.writeManualFirmware(firmware, 16));
        }
        else if (scenario == 2 || scenario == 3 || scenario == 7)
        {
            assert(service.writeManualFirmware(firmware, 16));
            if (scenario == 2) service.abortManualFirmware();
            else
            {
                Update.fail_end = true;
                Update.sdk_closed = scenario == 7;
                assert(!service.finishManualFirmware());
            }
        }
        else if (scenario == 4)
        {
            Update.fail_begin = true;
            assert(!service.writeManualFirmware(firmware, 16));
        }
        else if (scenario == 5)
            assert(!service.writeManualFirmware(firmware + 1, 16));
        else
            assert(!service.writeManualFirmware(firmware, sizeof(firmware)));
        retry(service, scenario < 4 ? 1 : 0);
    }
}
