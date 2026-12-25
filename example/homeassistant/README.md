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

An ordinary disconnect keeps the display queue and last completed ID in RAM.
Disabling MQTT or changing host, port or username clears that queue. When
still connected, Maclock also clears its own retained status and discovery
documents and announces `offline`. A broker that was already unreachable
cannot be cleaned up remotely. A restart loses duplicate history: clear
retained commands at the broker rather than relying on the device to filter
them.

### Isolated integration check

After [building the simulator](../../BUILD.md), set `MACLOCK_SIMULATOR` to
the executable. With Docker running, a local `eclipse-mosquitto:2` image,
Paho MQTT 2.x and PyYAML installed, run from the project root:

```sh
python3 -B tests/mosquitto_integration.py -v
```

This opt-in test starts a disposable broker using this example's configuration
on a random loopback port. It never pulls an image or starts Home Assistant.
It checks all 18 discovery IDs and topics, retained state, announcement after
Home Assistant's birth message, replay across reconnect and reboot, last will,
and cleanup on disable. It uses a temporary simulator profile and stops its
own container. This checks the MQTT contract, not the Home Assistant UI.
