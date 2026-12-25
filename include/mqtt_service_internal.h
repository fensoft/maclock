#pragma once

#include "mqtt_service.h"
#include "mqtt_inbox.h"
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
    uint32_t beacon_due_ms = 0;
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
};
