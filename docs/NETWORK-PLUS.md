# Network tools in Maclock Plus

Unlock Web access on the clock (System → Wi-Fi) before opening these panes.
Both settings and live data require that temporary permission. Use only a
trusted LAN and a dedicated, minimally privileged MQTT account. The clock
does not archive this configuration or the received values.

## MQTT face variables

Enable the existing MQTT connection. In **Maclock Plus → MQTT face variables**
assign up to six exact topics, such as `house/office/temperature`, and save.
Add a text layer in the face editor and insert e.g. `Desk: {mqtt.1} °C`.
The editor previews `--` rather than fetching private readings. Slots are
stable: clear one topic to disable only its slot.

Use printable ASCII topics up to 79 bytes, outside `maclock/`, restricted
broker topics and `homeassistant/status`. Values are plain printable ASCII
up to 48 bytes. Empty or invalid updates, offline slots and slots awaiting
their first update display `--`. Values are not templates. Topic changes
reconnect the clean session. Publish retained state for immediate refresh.
