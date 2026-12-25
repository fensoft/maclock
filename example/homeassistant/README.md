# Local MQTT demo

The example broker accepts anonymous clients. Only run it on an isolated
development network. For shared networks use individual broker credentials,
ACLs, and an isolated network; the device transport uses plain MQTT.
Configure the MQTT integration in Home Assistant with broker host `mqtt`
and port 1883. On the Maclock use the Docker host's LAN address instead.

Use non-retained commands. A retained command can run again on reconnect;
the embedded callback cannot distinguish a replay from a new command.
Use unique notification IDs, not retained timers, reboot or sound commands.
Discovery and availability may be retained. The transport buffers up to eight
incoming frames and reports rejected frames in `mqtt.droppedInbound` in
`/api/status`. Display policy remains one current message and one pending;
a newer pending message supersedes the older one. Duplicate IDs for the
current, pending or most recently completed message are ignored. A malformed
message does not consume its ID: correct it and resend with the same ID. A
rejection does not erase the last completed ID. Beacon
timeouts (1–3600 seconds) count visible time only. An alarm pauses the
remaining duration; a beacon already expired at interruption is not shown
again. A queued notification starts its timer only when displayed.
