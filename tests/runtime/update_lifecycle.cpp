#include "update_service_internal.h"
#include <freertos/task.h>
#include <cassert>
#include <cstring>

namespace {
enum class Launch { Deferred, Immediate, Fail };
Launch launch = Launch::Deferred;
TaskFunction_t scheduled;
void *argument;
uint32_t now;
unsigned checks, installs, refreshes;
UpdateService::State device;
UpdateService *facade;

void complete()
{
    auto run = scheduled;
    scheduled = nullptr;
    assert(run);
    run(argument);
}
}

uint32_t millis() { return now; }
void vTaskDelete(TaskHandle_t task) { assert(!task); }
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *, uint32_t,
                                   void *ctx, UBaseType_t, TaskHandle_t *, BaseType_t)
{
    assert(!scheduled && device.admission.owner && device.snapshot.busy);
    if (launch == Launch::Fail) return pdFAIL;
    scheduled = fn;
    argument = ctx;
    if (launch == Launch::Immediate) complete();
    return pdPASS;
}

size_t Preferences::putString(const char *, const char *value) { return strlen(value); }
bool UpdateService::begin(Preferences &prefs, bool)
{
    facade = this;
    state_ = &device;
    state_->preferences = &prefs;
    return true;
}

// Substitute only the actual network/flash operation, not admission, worker
// launch, completion, reconnect handling, prompts or release of the owner.
void UpdateService::State::run(WorkerAction action)
{
    assert(admission.owner && snapshot.busy);
    if (action == WorkerAction::Check)
    {
        ++checks;
        snapshot.update_available = true;
        strcpy(snapshot.latest_version, "2.0.0");
        snapshot.stage = UpdateStage::Available;
    }
    else if (action == WorkerAction::RefreshAssets)
    {
        ++refreshes;
        // A nested release check has finished but the refresh still owns
        // admission. Controls must not enable an operation it will refuse.
        snapshot.stage = UpdateStage::UpToDate;
        snapshot.busy = false;
        assert(facade->snapshot().busy && !facade->requestCheck());
        snapshot.stage = UpdateStage::Error;
    }
    else
    {
        assert(action == WorkerAction::Install);
        ++installs;
        snapshot.stage = UpdateStage::ReadyToReboot;
        snapshot.reboot_required = true;
    }
    snapshot.busy = false;
}

int main()
{
    UpdateService updates;
    Preferences prefs;
    updates.begin(prefs, true);
    WifiModeSnapshot wifi{};
    wifi.enabled = true;
    updates.tick(wifi, true, true);
    assert(!scheduled);
    wifi.connected = wifi.services_ready = true;
    // A zero-initialized deadline is not a snooze. The second half of a
    // 32-bit uptime must not suppress a new prompt.
    now = 0x80000010U;
    device.snapshot.update_available = true;
    strcpy(device.snapshot.latest_version, "1.5.0");
    updates.tick(wifi, true, false);
    assert(updates.consumePrompt());
    constexpr uint32_t day = 24U * 60 * 60 * 1000;
    now = UINT32_MAX - day + 1; // delay ends exactly at zero
    updates.dismiss(false);
    now += day - 1;
    updates.tick(wifi, true, false);
    assert(!updates.consumePrompt());
    ++now;
    updates.tick(wifi, true, false);
    assert(updates.consumePrompt());
    updates.dismiss(true);
    updates.tick(wifi, true, false);
    assert(!updates.consumePrompt());
    device.snapshot.update_available = false;
    device.pending_verify = true;
    assert(!updates.requestCheck() && !updates.needsNetworkCheck(wifi));
    device.pending_verify = false;
    device.recovery_ok = false;
    assert(!updates.requestCheck() && !updates.needsNetworkCheck(wifi));
    device.recovery_ok = true;
    updates.tick(wifi, true, true);
    assert(scheduled && updates.networkOperationActive());
    assert(!updates.requestCheck() && !updates.requestInstall() && !updates.requestAssetRefresh());
    updates.dismiss(false);
    wifi.connected = false;
    complete();
    assert(checks == 1 && !updates.networkOperationActive());
    wifi.connected = true;
    updates.tick(wifi, true, true);
    assert(!scheduled && !updates.consumePrompt());

    launch = Launch::Fail;
    device.asset_refresh_requested = true;
    assert(!updates.requestAssetRefresh() && !updates.networkOperationActive());
    assert(!updates.needsAssetRefresh(wifi) && updates.snapshot().stage == UpdateStage::Error);
    now += 30000;
    assert(updates.needsAssetRefresh(wifi));
    launch = Launch::Immediate;
    assert(updates.requestAssetRefresh() && refreshes == 1 && !updates.networkOperationActive());
    assert(updates.requestCheck());
    wifi.connected = false;
    updates.tick(wifi, true, true);
    assert(checks == 1);
    wifi.connected = true;
    updates.tick(wifi, true, true);
    assert(checks == 2 && !updates.networkOperationActive());
    assert(!updates.consumePrompt());
    now = day;
    updates.tick(wifi, false, false);
    assert(!updates.consumePrompt());
    updates.tick(wifi, true, false);
    assert(updates.consumePrompt());
    now += 0x80000001U;
    updates.tick(wifi, true, false);
    assert(updates.consumePrompt()); // the old snooze cannot reactivate
    assert(updates.requestInstall() && installs == 1 && updates.snapshot().reboot_required);
    assert(!updates.requestInstall() && !updates.requestCheck() && !updates.requestAssetRefresh());
    assert(!updates.needsAssetRefresh(wifi) && !updates.needsNetworkCheck(wifi));
}
