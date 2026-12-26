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

#include <array>
#include <cstring>

// The integration test exercises the same parser with real Ed25519 signatures.
struct SHA256Builder
{
    size_t hashed = 0;
    void begin() { hashed = 0; }
    void add(const uint8_t *, size_t n) { hashed += n; }
};
bool verify_uf2(SHA256Builder &, const uint8_t *signature) { return signature[0] == 42; }
#define MACLOCK_UPDATE_TEST_DOUBLES
#include "../include/signed_uf2.h"

constexpr size_t kFirmwarePrefixSize = 288;
constexpr size_t kAppSlotSize = 511;
#include "../include/firmware_stream.h"
using namespace update_detail;
constexpr int UPDATE_SIZE_UNKNOWN = -1, U_FLASH = 0;
enum class UpdateStage { Idle, UploadingFirmware, Error, ReadyToReboot };

struct UpdateService
{
    struct State
    {
        struct Snapshot
        {
            char current_version[32] = "2.0.0";
            UpdateStage stage = UpdateStage::Idle;
            bool busy = false, reboot_required = false;
            bool assets_only = true, prompt_pending = true;
            int progress = 88;
            uint16_t changed_assets = 8, project_conflicts = 2;
            char message[160] = {};
        } snapshot;
        UpdateAdmission admission;
        FirmwareStream firmware_stream;
        bool recovery_ok = true, pending_verify = false;
        uint32_t manual_generation = 0;
        bool manual_upload = false;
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

#include "../src/update_firmware.cpp"
#include "../src/update_manual_upload.cpp"

static std::array<uint8_t, 1536> fixture()
{
    std::array<uint8_t, 1536> data{};
    for (unsigned n = 0; n < 3; ++n)
    {
        uint8_t *block = data.data() + n * 512;
        const uint32_t header[] = {0x0a324655, 0x9e5d5157, 0x2000u + (n == 2),
                                   n == 1 ? 256u : 0u, n == 2 ? 64u : 256u - n,
                                   n, 3, 0xc47e5767};
        memcpy(block, header, sizeof header);
        block[32] = n == 2 ? 42 : 0xe9;
        const uint32_t end = 0x0ab16f30;
        memcpy(block + 508, &end, 4);
    }
    return data;
}

static auto image = fixture();
static uint8_t *firmware = image.data();

static void retry(UpdateService &service, unsigned expected_aborts)
{
    const auto &state = service.state;
    assert(!state.snapshot.busy && !state.snapshot.reboot_required);
    assert(!state.manual_upload);
    assert(!state.firmware_stream.active());
    assert(state.snapshot.stage == UpdateStage::Error && state.snapshot.message[0]);
    const String error = state.snapshot.message;
    service.abortManualFirmware();
    assert(error == state.snapshot.message);
    assert(!Update.running && Update.aborts == expected_aborts);

    Update = {};
    assert(service.beginManualFirmware("retry.uf2"));
    assert(service.writeManualFirmware(firmware, 3));
    assert(service.writeManualFirmware(firmware + 3, image.size() - 3));
    assert(service.finishManualFirmware());
    assert(!state.snapshot.busy && state.snapshot.reboot_required);
    assert(!state.manual_upload);
    assert(!state.firmware_stream.active());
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
    part.filename = "fixture.uf2";
    part.buf = firmware;
    part.currentSize = image.size();
    auto send = [&](HTTPUploadStatus status) {
        part.status = status;
        transfer.receive(sink, part);
    };
    for (int scenario = 0; scenario < 5; ++scenario)
    {
        Update = {};
        send(UPLOAD_FILE_START);
        send(UPLOAD_FILE_WRITE);
        part.totalSize = image.size() + (scenario == 2);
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

static void test_ota_stream()
{
    // The signed manifest names the decoded image, not its UF2 envelope.
    for (size_t expected : {kAppSlotSize, kAppSlotSize - 1})
    {
        FirmwareStream stream;
        SHA256Builder digest;
        String error;
        Update = {};
        stream.begin(FirmwareFormat::SignedUf2, expected, &digest);
        const bool ok = stream.append(firmware, image.size(), error);
        assert(ok == (expected == kAppSlotSize));
        if (ok)
        {
            assert(stream.verify(error));
            assert(digest.hashed == kAppSlotSize);
        }
        stream.reset();
        assert(!Update.running);
    }
    FirmwareStream stream;
    SHA256Builder digest;
    String error;
    Update = {};
    auto corrupt = fixture();
    corrupt[1024 + 32] ^= 1;
    stream.begin(FirmwareFormat::SignedUf2, kAppSlotSize, &digest);
    assert(stream.append(corrupt.data(), corrupt.size(), error));
    assert(!stream.verify(error));
    stream.reset();
    assert(Update.aborts == 1 && !Update.running);
}

int main()
{
    test_ota_stream();
    for (const char *version : {"1.8.1", "2.0.0", "2.0.1", "2.1.0", "10.0.0", "invalid"})
    {
        const bool legacy = !strcmp(version, "1.8.1");
        assert(select_firmware(version, false, true) ==
               (legacy ? FirmwareFormat::Bin : FirmwareFormat::Missing));
        assert(select_firmware(version, true, true) == FirmwareFormat::SignedUf2);
        assert(select_firmware(version, true, false) == FirmwareFormat::SignedUf2);
        assert(select_firmware(version, false, false) == FirmwareFormat::Missing);
        UpdateService service;
        strcpy(service.state.snapshot.current_version, version);
        Update = {};
        assert(service.beginManualFirmware("upgrade.BIN") == legacy);
        if (legacy)
        {
            uint8_t raw[kAppSlotSize] = {0xe9};
            assert(service.writeManualFirmware(raw, 50));
            assert(service.writeManualFirmware(raw + 50, sizeof raw - 50));
            assert(service.finishManualFirmware());
            assert(service.snapshot().reboot_required);
        }
        else assert(!Update.running && !service.snapshot().busy);

        UpdateService signed_upload;
        strcpy(signed_upload.state.snapshot.current_version, version);
        assert(signed_upload.beginManualFirmware("upgrade.UF2"));
        assert(signed_upload.writeManualFirmware(firmware, image.size()));
        assert(signed_upload.finishManualFirmware());
    }
    test_http_commit();
    UpdateService blocked;
    assert(!blocked.beginManualFirmware("raw.bin"));
    for (size_t size : {1024u, 1535u, 1536u})
    {
        UpdateService service;
        Update = {};
        auto bad = fixture();
        bad[1024 + 32] ^= 1;
        assert(service.beginManualFirmware("bad.uf2"));
        assert(service.writeManualFirmware(bad.data(), size));
        assert(!service.finishManualFirmware());
        retry(service, 1);
    }
    blocked.state.pending_verify = true;
    assert(!blocked.beginManualFirmware("test.uf2"));
    blocked.state.pending_verify = false;
    blocked.state.recovery_ok = false;
    assert(!blocked.beginManualFirmware("test.uf2"));
    for (size_t length : {size_t(0), size_t(1), kFirmwarePrefixSize - 1, kFirmwarePrefixSize})
    {
        UpdateService service;
        Update = {};
        assert(service.beginManualFirmware("test.uf2"));
        const auto started = service.snapshot();
        assert(!started.changed_assets && !started.project_conflicts);
        assert(started.busy && !started.assets_only && !started.prompt_pending);
        assert(started.stage == UpdateStage::UploadingFirmware && started.progress == 0);
        assert(!strcmp(started.message, "Uploading firmware"));
        if (length) assert(service.writeManualFirmware(firmware, length));
        assert(!service.finishManualFirmware());
        retry(service, 0);
    }
    for (unsigned scenario = 0; scenario < 8; ++scenario)
    {
        UpdateService service;
        Update = {};
        assert(service.beginManualFirmware("test.uf2"));
        const auto started = service.snapshot();
        assert(!started.changed_assets && !started.project_conflicts);
        assert(started.busy && !started.assets_only && !started.prompt_pending);
        assert(started.stage == UpdateStage::UploadingFirmware && started.progress == 0);
        assert(!strcmp(started.message, "Uploading firmware"));
        if (scenario < 2)
        {
            Update.short_write = scenario + 1;
            assert(!service.writeManualFirmware(firmware, image.size()));
        }
        else if (scenario == 2 || scenario == 3 || scenario == 7)
        {
            assert(service.writeManualFirmware(firmware, image.size()));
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
            assert(!service.writeManualFirmware(firmware, image.size()));
        }
        else if (scenario == 5)
        {
            auto bad = fixture();
            bad[32] = 0;
            assert(!service.writeManualFirmware(bad.data(), bad.size()));
        }
        else
        {
            auto oversized = fixture();
            oversized[512 + 16] = 0; // 256 + 256 exceeds the test slot by one byte
            oversized[512 + 17] = 1;
            assert(!service.writeManualFirmware(oversized.data(), oversized.size()));
        }
        retry(service, scenario < 4 ? 1 : 0);
    }
}
