#include "checked_preferences.h"
#include "runtime_metrics.h"
#include "mqtt_service.h"
#include "mqtt_service_internal.h"

#include <ArduinoJson.h>

#include "audio_volume.h"
#include "brightness.h"
#include "maclock_version.h"
#include "sound_selector.h"
#include <WiFi.h>

#ifndef MACLOCK_LOCAL
#include <Esp.h>
#endif

using namespace mqtt_detail;

namespace
{
#define MACLOCK_MQTT_COMBINED_SOURCE
MqttService *active_mqtt_service = nullptr;
static constexpr const char *kScreensaverNames[] = {
    "Off", "After Dark", "Starfield", "Bouncing Mac",
    "Matrix Rain", "Pipes", "Flying Clocks", "Random",
    "Flying Toasters", "Marquee Message", "Digital Rain Clock",
    "Mystify", "Aquarium", "Game of Life", "Maze", "Error Parade",
    "Rainy Window", "Fireworks", "Photo Slideshow"};

int option_index(
    const String &value,
    const char *const *options, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (value.equalsIgnoreCase(options[i]))
            return static_cast<int>(i);
    }
    return -1;
}

bool valid_host(const char *host)
{
    if (!host || !host[0] || strlen(host) > kMqttHostMaxLength)
        return false;
    for (const char *cursor = host; *cursor; ++cursor)
    {
        if (isspace(static_cast<unsigned char>(*cursor)) ||
            *cursor == '/' || *cursor == '\\')
            return false;
    }
    return true;
}

void build_topic(
    char *destination, size_t size,
    const MqttService::State &state,
    const char *suffix);
#include "mqtt_home_assistant.cpp"
#include "mqtt_commands.cpp"
#include "mqtt_transport.cpp"
} // namespace


MqttService::State &MqttService::state()
{
    return *state_;
}

void MqttService::begin(
    Preferences &preferences, MqttEventSink &events)
{
    if (!state_)
        state_ = new State();
    active_mqtt_service = this;
    state_->preferences = &preferences;
    state_->events = &events;
    state_->settings.enabled = preferences.getBool("mqtt_on", false);
    copy_text(
        state_->settings.host,
        preferences.getString("mqtt_host", ""));
    state_->settings.port = preferences.getUShort("mqtt_port", 1883);
    if (!state_->settings.port)
        state_->settings.port = 1883;
    copy_text(
        state_->settings.username,
        preferences.getString("mqtt_user", ""));
    copy_text(
        state_->password,
        preferences.getString("mqtt_pass", ""));
    copy_text(
        state_->snapshot.sound,
        preferences.getString("mqtt_sound", "/quack.mp3"));
    state_->snapshot.sound_volume = audio_volume_nearest_level(
        preferences.getUChar("mqtt_vol", 80));
    state_->snapshot.backlight =
        preferences.getUChar("brightness", 6);
    if (state_->snapshot.backlight > kBrightnessMax)
        state_->snapshot.backlight = 6;
    state_->snapshot.do_not_disturb =
        preferences.getBool("mqtt_dnd", false);
    const uint8_t screensaver = preferences.getUChar(
        "screen_mode", 0);
    copy_text(
        state_->snapshot.screensaver,
        screensaver < sizeof(kScreensaverNames) /
                          sizeof(kScreensaverNames[0])
            ? kScreensaverNames[screensaver]
            : kScreensaverNames[0]);
    copy_text(
        state_->snapshot.firmware_version, MACLOCK_VERSION);
#ifndef MACLOCK_LOCAL
    const uint64_t chip_id = ESP.getEfuseMac();
    snprintf(
        state_->snapshot.device_id,
        sizeof(state_->snapshot.device_id),
        "maclock_%012llx",
        static_cast<unsigned long long>(chip_id & 0xFFFFFFFFFFFFULL));
    state_->client.onMessage(mqtt_message_received);
#else
    copy_text(state_->snapshot.device_id, "maclock_simulator");
    state_->client.onMessage(mqtt_message_received);
#endif
    snprintf(
        state_->snapshot.topic_base,
        sizeof(state_->snapshot.topic_base),
        "maclock/%s",
        state_->snapshot.device_id + strlen("maclock_"));
    copy_text(
        state_->snapshot.status,
        state_->settings.enabled ? "Waiting for Wi-Fi" : "Disabled");
    refresh_snapshot(*state_);
}

bool MqttService::configure(
    const MqttSettings &settings,
    const char *new_password,
    bool clear_password)
{
    if (!state_ || !state_->preferences ||
        (settings.enabled && !valid_host(settings.host)) ||
        !settings.port ||
        strlen(settings.username) > kMqttUsernameMaxLength ||
        (new_password && strlen(new_password) > kMqttPasswordMaxLength))
    {
        return false;
    }

    const bool endpoint_changed =
        strcmp(settings.host, state_->settings.host) ||
        settings.port != state_->settings.port ||
        strcmp(settings.username, state_->settings.username);
    const bool reset_session = !settings.enabled || endpoint_changed;
    stop(reset_session);

    auto &store = *state_->preferences;
    if (ChangedPreferences(store).putBool("mqtt_on", settings.enabled) != 1 ||
        !savePreferenceText(store, "mqtt_host", settings.host) ||
        ChangedPreferences(store).putUShort("mqtt_port", settings.port) != sizeof(settings.port) ||
        !savePreferenceText(store, "mqtt_user", settings.username))
        return false;
    state_->settings = settings;
    // Keep an in-progress notification across a transport reconnect only.
    // Never carry an old broker's messages into a different session.
    if (reset_session)
        clear_messages(*state_);
    if (clear_password)
    {
        state_->password[0] = '\0';
        ChangedPreferences(*state_->preferences).putString("mqtt_pass", "");
    }
    else if (new_password && new_password[0])
    {
        copy_text(state_->password, new_password);
        ChangedPreferences(*state_->preferences).putString("mqtt_pass", new_password);
    }
    copy_text(
        state_->snapshot.status,
        settings.enabled ? "Waiting for Wi-Fi" : "Disabled");
    if (!state_->connected) state_->rate = MqttRate{};
    refresh_snapshot(*state_);
    return true;
}

bool MqttService::restore(const MqttBackup &backup)
{
    if (!backup.present) return true; // older archives leave MQTT alone
    if (!state_ || !state_->preferences) return false;
    MqttBackup current;
    current.settings = state_->settings;
    current.password_set = state_->password[0] != 0;
    if (backup.conflictsWith(current) || !configure(backup.settings, nullptr, false))
        return false;

    auto &store = *state_->preferences;
    if (!savePreferenceText(store, "mqtt_sound", backup.sound) ||
        ChangedPreferences(store).putUChar("mqtt_vol", backup.volume) != 1 ||
        ChangedPreferences(store).putBool("mqtt_dnd", backup.quiet) != 1)
        return false;
    copy_text(state_->snapshot.sound, backup.sound);
    state_->snapshot.sound_volume = backup.volume;
    state_->snapshot.do_not_disturb = backup.quiet;
    state_->status_dirty = true;
    return true;
}

void MqttService::tick(
    const WifiModeSnapshot &wifi,
    bool display_allowed,
    uint32_t now_ms)
{
    if (!state_)
        return;
    active_mqtt_service = this;
    const bool timer_active =
        state_->events && state_->events->mqttTimerActive();
    if (state_->snapshot.wifi_rssi != wifi.rssi ||
        (wifi.forecast_valid && state_->snapshot.temperature != wifi.current_temperature))
        state_->telemetry_dirty = true;
    if (state_->snapshot.temperature_valid != wifi.forecast_valid ||
        state_->snapshot.timer_active != timer_active)
        state_->status_dirty = true;
    state_->snapshot.wifi_rssi = wifi.rssi;
    state_->snapshot.temperature_valid = wifi.forecast_valid;
    state_->snapshot.temperature = wifi.current_temperature;
    state_->snapshot.timer_active = timer_active;
    display_allowed =
        display_allowed && !state_->snapshot.do_not_disturb;

#ifndef MACLOCK_LOCAL
    const bool network_ready =
        state_->settings.enabled && valid_host(state_->settings.host) &&
        wifi.enabled && wifi.connected && !wifi.portal_active;
#else
    const bool network_ready =
        state_->settings.enabled && valid_host(state_->settings.host);
#endif
    if (!network_ready)
    {
        if (state_->connected || state_->connecting)
            stop(false);
        copy_text(
            state_->snapshot.status,
            !state_->settings.enabled
                ? "Disabled"
                : (!valid_host(state_->settings.host)
                       ? "Broker setup is required"
                       : "Waiting for Wi-Fi"));
    }
    else
    {
        if (!state_->connected && !state_->connecting &&
            state_->rate.mayConnect(now_ms))
        {
            copy_text(state_->snapshot.status, "Connecting");
            connect_client(*state_);
        }
        if (state_->connecting)
        {
            if (!state_->client.loop())
            {
                state_->connecting = false;
                state_->snapshot.connected = false;
                copy_text(state_->snapshot.status, "Connection failed");
                state_->rate.failed(millis());
            }
#ifdef MACLOCK_LOCAL
            else if (state_->client.connected())
                connected_client(*state_);
#endif
        }
        if (state_->connected)
        {
            if (!state_->client.loop())
            {
                state_->inbox.clear();
                state_->connected = false;
                state_->snapshot.connected = false;
                copy_text(state_->snapshot.status, "Connection lost");
                state_->rate.failed(millis());
            }
            else
            {
                state_->rate.stable(millis());
                MqttInbox::Frame frame;
                for (size_t i = 0; i < MqttInbox::capacity && state_->inbox.pop(frame); ++i)
                {
                    process_inbound(*state_, now_ms, frame.topic, frame.payload);
                    // The first notification becomes current before a later
                    // frame can replace the one supported pending message.
                    promote_pending(*state_);
                }
                if (state_->discovery_due_ms &&
                    static_cast<int32_t>(
                        now_ms - state_->discovery_due_ms) >= 0)
                {
                    state_->discovery_due_ms = 0;
                    publish_discovery(*state_);
                    state_->status_dirty = true;
                }
            }
        }
    }

    update_display(*state_, display_allowed, now_ms);
    if (state_->connected && (state_->status_dirty || state_->telemetry_dirty) &&
        state_->rate.canPublish(millis(), state_->status_dirty))
        publish_status(*state_);
}

void MqttService::stop(bool remove_discovery)
{
    if (!state_)
        return;
    if (state_->connected)
    {
        char availability[80];
        build_topic(
            availability, sizeof(availability),
            *state_, "availability");
        if (remove_discovery)
        {
            char discovery_topic[96];
            snprintf(
                discovery_topic, sizeof(discovery_topic),
                "homeassistant/device/%s/config",
                state_->snapshot.device_id);
            state_->client.publish(discovery_topic, "", true, 1);
            char status_topic[80];
            build_topic(status_topic, sizeof(status_topic), *state_, "status");
            state_->client.publish(status_topic, "", true, 1);
        }
        state_->client.publish(availability, "offline", true, 1);
    }
    if (state_->connected || state_->connecting)
        state_->client.disconnect();
    state_->inbox.clear();
    state_->discovery_due_ms = 0;
    state_->connected = false;
    state_->connecting = false;
    state_->snapshot.connected = false;
}

void MqttService::acknowledgeCurrent()
{
    if (!state_ || !state_->has_current ||
        state_->current.kind != MqttMessageKind::Notification)
        return;
    finish_current(*state_, "acknowledged");
    promote_pending(*state_);
    if (state_->connected)
        publish_status(*state_);
}

bool MqttService::displayActive() const
{
    return state_ && state_->has_current && state_->current_visible;
}

MqttSnapshot MqttService::snapshot() const
{
    if (!state_)
        return MqttSnapshot();
    refresh_snapshot(*state_);
    return state_->snapshot;
}
