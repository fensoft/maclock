#include "mqtt_service_internal.h"
#include <ArduinoJson.h>

namespace mqtt_detail
{
const char *kind_state(MqttMessageKind kind)
{
    return kind == MqttMessageKind::Beacon
               ? "beacon"
               : "notification";
}

void refresh_snapshot(MqttService::State &state)
{
    state.snapshot.settings = state.settings;
    state.snapshot.password_set = state.password[0] != '\0';
    state.snapshot.connected = state.connected;
    copy_text(
        state.snapshot.display_state,
        state.has_current
            ? (state.current_visible
                   ? kind_state(state.current.kind)
                   : "queued")
            : (state.has_pending ? "queued" : "idle"));
    copy_text(
        state.snapshot.current_id,
        state.has_current ? state.current.id : "");
    copy_text(
        state.snapshot.pending_id,
        state.has_pending ? state.pending.id : "");
}

void set_last(
    MqttService::State &state,
    const char *id,
    const char *result,
    const char *error)
{
    copy_text(state.snapshot.last_id, id);
    copy_text(state.snapshot.last_result, result);
    copy_text(state.snapshot.last_error, error);
    state.status_dirty = true;
    refresh_snapshot(state);
}

static bool duplicate_id(
    const MqttService::State &state,
    const char *id)
{
    return (state.has_current && !strcmp(state.current.id, id)) ||
           (state.has_pending && !strcmp(state.pending.id, id)) ||
           (state.last_completed_id[0] && !strcmp(state.last_completed_id, id)) ||
           (!strcmp(state.snapshot.last_result, "superseded") &&
            !strcmp(state.snapshot.last_id, id));
}

void queue_message(
    MqttService::State &state,
    const MqttMessage &message)
{
    if (duplicate_id(state, message.id))
    {
        state.status_dirty = true;
        return;
    }
    state.history.add(message);
    if (state.has_pending)
    {
        set_last(
            state, state.pending.id, "superseded",
            "Replaced by a newer pending message");
    }
    state.pending = message;
    state.has_pending = true;
    state.status_dirty = true;
    refresh_snapshot(state);
}

bool parse_message(
    MqttService::State &state,
    const String &payload,
    MqttMessageKind kind,
    MqttMessage &message)
{
    JsonDocument document;
    const DeserializationError error =
        deserializeJson(document, payload);
    if (error)
    {
        set_last(state, "", "rejected", "Invalid JSON payload");
        return false;
    }

    JsonVariantConst data = document["data"];
    const char *id = document["id"] | "";
    if (!id[0])
        id = data["id"] | "";
    const char *text = document["message"] | "";
    const char *title = document["title"] | "";
    if (!id[0] || strlen(id) > kMqttMessageIdMaxLength ||
        !text[0] || strlen(text) > kMqttMessageTextMaxLength ||
        strlen(title) > kMqttMessageTitleMaxLength)
    {
        set_last(
            state,
            strlen(id) <= kMqttMessageIdMaxLength ? id : "",
            "rejected", "Invalid id, title, or message");
        return false;
    }

    message.kind = kind;
    const char *priority = document["priority"] | (data["priority"] | "");
    message.high = !strcmp(priority, "high");
    copy_text(message.id, id);
    copy_text(
        message.title,
        title[0]
            ? title
            : (kind == MqttMessageKind::Beacon
                   ? "Beacon"
                   : "Notification"));
    copy_text(message.message, text);
    if (kind == MqttMessageKind::Beacon)
    {
        JsonVariantConst timeout_value = document["timeout"];
        if (!timeout_value.is<int>())
            timeout_value = data["timeout"];
        if (!timeout_value.is<int>())
        {
            set_last(state, id, "rejected", "Beacon timeout is required");
            return false;
        }
        const int timeout = timeout_value.as<int>();
        if (timeout < 1 || timeout > 3600)
        {
            set_last(
                state, id, "rejected",
                "Beacon timeout must be between 1 and 3600 seconds");
            return false;
        }
        message.timeout_seconds = static_cast<uint16_t>(timeout);
    }
    return true;
}


void promote_pending(MqttService::State &state)
{
    if (state.has_current || !state.has_pending)
        return;
    state.current = state.pending;
    state.has_current = true;
    state.has_pending = false;
    state.current_visible = false;
    state.beacon_remaining_ms =
        state.current.kind == MqttMessageKind::Beacon
            ? static_cast<uint32_t>(state.current.timeout_seconds) * 1000UL
            : 0;
    state.status_dirty = true;
    refresh_snapshot(state);
}

void finish_current(MqttService::State &state, const char *result)
{
    if (!state.has_current)
        return;
    if (state.current_visible && state.events)
        state.events->hideMqttMessage();
    copy_text(state.last_completed_id, state.current.id);
    if (strcmp(result, "auto_acknowledged"))
        state.history.acknowledge(state.current.id);
    set_last(state, state.current.id, result);
    state.has_current = false;
    state.current_visible = false;
    state.beacon_shown_ms = 0;
    state.beacon_remaining_ms = 0;
    refresh_snapshot(state);
}

void clear_messages(MqttService::State &state)
{
    if (state.current_visible && state.events)
        state.events->hideMqttMessage();
    state.has_current = state.has_pending = state.current_visible = false;
    state.current = {};
    state.pending = {};
    state.beacon_shown_ms = state.beacon_remaining_ms = 0;
    state.last_completed_id[0] = 0;
    state.history.clear();
    set_last(state, "", "");
}

void update_display(MqttService::State &state, bool display_allowed, uint32_t now_ms)
{
    if (state.current_visible && state.current.kind == MqttMessageKind::Beacon)
    {
        const uint32_t elapsed = now_ms - state.beacon_shown_ms;
        if (elapsed >= state.beacon_remaining_ms)
            finish_current(state, "auto_acknowledged");
        else if (!display_allowed)
            state.beacon_remaining_ms -= elapsed;
    }

    promote_pending(state);
    if (state.has_current && state.current_visible != display_allowed)
    {
        if (display_allowed)
        {
            state.beacon_shown_ms = now_ms;
            if (state.events) state.events->showMqttMessage(state.current);
        }
        else if (state.events)
            state.events->hideMqttMessage();
        state.current_visible = display_allowed;
        state.status_dirty = true;
    }
    refresh_snapshot(state);
}
} // namespace mqtt_detail
