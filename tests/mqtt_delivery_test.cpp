#ifdef NDEBUG
#undef NDEBUG
#endif
#include "mqtt_service_internal.h"
#include <cassert>
#include <cstring>
#include <string>
#include <vector>

// No sockets, clocks or hardware. Supply the queue with a recording display.
LocalMqttClient::LocalMqttClient() = default;
LocalMqttClient::~LocalMqttClient() = default;
struct Display : MqttEventSink
{
    std::vector<std::string> log;
    void showMqttMessage(const MqttMessage &message) override { log.emplace_back(message.id); }
    void hideMqttMessage() override { log.emplace_back("hide"); }
    bool playMqttSound(const char *, uint8_t) override { return false; }
    void setMqttBacklight(uint8_t) override {}
    void stopMqttSound() override {}
    bool controlMqttTimer(bool) override { return false; }
    bool setMqttScreensaver(uint8_t, bool) override { return false; }
    void rebootMqttDevice() override {}
    bool mqttTimerActive() const override { return false; }
};

int main()
{
    using namespace mqtt_detail;
    Display display;
    MqttService::State state;
    state.events = &display;
    MqttService::State other;
    auto first = inbound_callback(state);
    auto second = inbound_callback(other);
    String topic = "fixture", payload = "first";
    first(topic, payload);
    payload = "second";
    second(topic, payload);
    MqttInbox::Frame frame;
    assert(state.inbox.pop(frame) && frame.payload == "first" && !state.inbox.pop(frame));
    assert(other.inbox.pop(frame) && frame.payload == "second" && !other.inbox.pop(frame));
    auto beacon = [&](const char *id, int seconds) {
        const auto json = std::string(R"({"message":"test","id":")") + id +
                          R"(","timeout":)" + std::to_string(seconds) + "}";
        MqttMessage message;
        if (!parse_message(state, json.c_str(), MqttMessageKind::Beacon, message)) return false;
        queue_message(state, message);
        return true;
    };
    assert(!beacon("low", 0) && !beacon("high", 3601));
    assert(beacon("short", 1));
    const uint32_t start = UINT32_MAX - 299;
    update_display(state, false, start - 5000); // queued, not yet visible
    assert(display.log.empty());
    update_display(state, true, start);
    update_display(state, false, start + 400); // alarm interrupts after 400 ms
    update_display(state, false, start + 40000);
    update_display(state, true, start + 50000);
    update_display(state, true, start + 50599);
    assert(state.current_visible);
    update_display(state, true, start + 50600);
    assert(!state.has_current && !strcmp(state.snapshot.last_result, "auto_acknowledged"));
    assert((display.log == std::vector<std::string>{"short", "hide", "short", "hide"}));

    assert(beacon("long", 3600));
    update_display(state, true, 60000);
    assert(beacon("next", 1));
    update_display(state, true, 3659999);
    assert(!strcmp(state.snapshot.current_id, "long"));
    // Expiration and alarm preemption in the same tick must not re-show
    // the expired beacon, even for one frame.
    update_display(state, false, 3660000);
    assert(!strcmp(state.snapshot.last_id, "long"));
    assert(!strcmp(state.snapshot.current_id, "next") && !state.current_visible);
    update_display(state, true, 3700000);
    assert(display.log.back() == "next");
    update_display(state, true, 3701000);
    assert(!state.has_current && !state.has_pending);

    assert(beacon("old", 20));
    update_display(state, true, 4000000);
    assert(beacon("pending", 1));
    clear_messages(state);
    const auto count = display.log.size();
    assert(display.log.back() == "hide");
    clear_messages(state);
    update_display(state, true, 4001000);
    assert(display.log.size() == count && !strcmp(state.snapshot.display_state, "idle"));
    assert(!state.snapshot.current_id[0] && !state.snapshot.pending_id[0]);
    assert(!state.snapshot.last_id[0] && !state.last_completed_id[0]);
}
