#pragma once

#include <algorithm>
#include "mqtt_service.h"
#include "mqtt_inbox.h"
#include "mqtt_history.h"
#include "mqtt_rate.h"

#ifndef MACLOCK_LOCAL
#include <MQTT.h>
#include <NetworkClient.h>
#else
#include "local_mqtt_client.h"
#endif

struct MqttService::State
{
    Preferences *preferences = nullptr;
    MqttEventSink *events = nullptr;
    MqttSettings settings;
    MqttSnapshot snapshot;
    char password[kMqttPasswordMaxLength + 1] = "";
    MqttMessage current;
    MqttMessage pending;
    // Diagnostics also record malformed commands; they are not delivery history.
    char last_completed_id[kMqttMessageIdMaxLength + 1] = "";
    bool has_current = false;
    bool has_pending = false;
    bool current_visible = false;
    uint32_t beacon_shown_ms = 0;
    uint32_t beacon_remaining_ms = 0;
    bool status_dirty = true;
#ifndef MACLOCK_LOCAL
    NetworkClient network;
    MQTTClient client{768, 12288};
#else
    LocalMqttClient client;
#endif
    bool connected = false;
    bool connecting = false;
    MqttRate rate;
    bool telemetry_dirty = false;
    uint32_t discovery_due_ms = 0;
    MqttInbox inbox;
    MqttVariables variables;
    MqttHistory history;
};

namespace mqtt_detail
{
inline constexpr const char *kScreensaverNames[] = {
    "Off", "After Dark", "Starfield", "Bouncing Mac",
    "Matrix Rain", "Pipes", "Flying Clocks", "Random",
    "Flying Toasters", "Marquee Message", "Digital Rain Clock",
    "Mystify", "Aquarium", "Game of Life", "Maze", "Error Parade",
    "Rainy Window", "Fireworks", "Photo Slideshow", "Saver Studio"};

template <size_t Size>
void copy_text(char (&destination)[Size], const char *source)
{
    const size_t length = source ? std::min<size_t>(Size - 1, strlen(source)) : 0;
    if (length) memcpy(destination, source, length);
    destination[length] = 0;
}

template <size_t Size>
void copy_text(char (&destination)[Size], const String &source)
{
    copy_text(destination, source.c_str());
}

void refresh_snapshot(MqttService::State &state);
void set_last(MqttService::State &state, const char *id,
              const char *result, const char *error = "");
void build_topic(char *destination, size_t size, const MqttService::State &state,
                 const char *suffix);
void process_inbound(MqttService::State &state, uint32_t now_ms,
                     const String &topic, const String &payload);
void publish_status(MqttService::State &state);
void publish_discovery(MqttService::State &state);
bool connect_client(MqttService::State &state);
void connected_client(MqttService::State &state);

// The callback belongs to the client embedded in this state. Do not process
// commands or recursively publish from inside a transport callback.
inline auto inbound_callback(MqttService::State &state)
{
    return [&state](String &topic, String &payload) {
        if (!state.inbox.push(topic, payload))
        {
            ++state.snapshot.dropped_inbound;
            set_last(state, "", "rejected", "MQTT inbox full or frame too large");
        }
    };
}

bool parse_message(
    MqttService::State &state,
    const String &payload,
    MqttMessageKind kind,
    MqttMessage &message);
void queue_message(
    MqttService::State &state,
    const MqttMessage &message);
void finish_current(MqttService::State &state, const char *result);
void promote_pending(MqttService::State &state);

void clear_messages(MqttService::State &state);
void update_display(MqttService::State &state, bool display_allowed, uint32_t now_ms);
} // namespace mqtt_detail
