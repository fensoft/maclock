# Maclock Plus

[Guide en français](MACLOCK-PLUS.fr.md) · [Network integrations](NETWORK-PLUS.md)

Open **Maclock Plus** in the local web panel. Settings are opt-in. The new
preferences use a separate namespace and are not part of legacy backup v3.

## Smart floppy

Assign independent actions to insertion and removal: play the configured
floppy effect, start a 1–1,440 minute timer when idle, or launch the chosen
screensaver. Select a screensaver other than Off first. The switch cannot
identify a particular disk. Only stable changes (80 ms) in clock mode count;
boots, alerts, transfers and emulator handoffs do not replay old edges.

## Face rotation

Choose up to 16 projects, in order. Intervals align to local clock time. Weekdays
start with Monday; weather uses sunny, cloudy, rainy (first slot when offline).
Short lists repeat. Turning rotation off restores the manually selected face;
rotation never writes the changing face to flash.

## Pomodoro

Open **Configuration → System → Tools → Maclock Plus**. Start, pause and
reset a focus cycle on the clock, or configure work, rest and target count
in the web panel. Saving resets the session. Stages advance by elapsed time,
including while alerts take priority. Sessions do not survive restart.

## World clock

Set up to four city names and signed offsets in minutes from Maclock local time.
Use **Next** to bring a city to the top. This works offline; adjust offsets when
cities change daylight saving time on different dates.

## Countdown

Choose a label and target date in the clock’s local time. The desktop on the
clock shows remaining days and hh:mm:ss. Invalid RTC time gives a dash, not a
false countdown. The target persists on restart and stops at zero.

## Display palettes

Classic preserves RGB565. Negative, amber, green phosphor and grayscale paper
are applied to all LVGL windows and faces at flush time. They never alter saved
images, calibration or the emulator's own display path.

## Pocket Arcade

Use the arrows on Maclock Plus to find two native games. In Reflex, hit Stop
after GO; an early press loses the round. In Memory, repeat the A/B/C sequence
after it disappears. Each round adds one symbol up to nine. No ROM or Wi-Fi required.

## Pixel

A native pixel cat walks while awake. Feed it, play at the cost of one food
point, or let it sleep. Food and fun decline every ten minutes. Sleep protects
fun; restarting resets the pet. The animation uses no image files.

## Terminal

Three read-only shortcuts show firmware and uptime, IP and MQTT state, or
RTC and sync age. This is a local status console, not a remote shell.

## Parody alerts

Open the ;-) page to browse deliberately fictional system messages. These
are manually invoked, labelled PARODY, never raised over an actual fault
or alarm. OK returns to the clock.

## Jukebox

Choose up to 12 installed MP3s in playback order, or leave the list empty for
all sounds. Use the clock’s Jukebox page to play, stop, skip or go back.
The bars indicate decoded sample peaks, not the physical speaker volume.
Playback stops at the end of the list, on leaving the page or on interruption.

## Interactive diagnostics

From the Diagnostics page inside Plus, move the encoder, touch the upper area
and check the live switch levels. RGB cycles red, green, blue, white and black.
I2C probes the known board addresses on demand. Sound plays the stock effect
and returns to the input monitor. This does not write calibration or format storage.

## Live status API

Open **Live status** or GET `/api/plus/live` for a temporary TCP port and path.
Within 30 seconds connect a WebSocket on the same host and returned port,
path `/live`, using the web panel origin. One read-only client receives JSON
every second: uptime in ms, local time and validity, timer seconds, floppy and
RSSI. The simulator binds to loopback. No control commands, credentials or
notifications are sent. The ordinary HTTP status loop remains the fallback.

## Screen mirror

Enable **Web access** on the device, then open **Screen mirror** directly from
the web desktop (`#mirror`). It requests a
304×224 RGB565 image twice per second. Turn on **Send taps** to control the
logical screen. Local touch wins. The preview is unavailable in Mini vMac,
the Wi-Fi access page, setup, transfers and calibration. The PSRAM buffer is
released after five seconds without requests. Only use on a trusted LAN;
the five-minute maintenance grant covers all connected clients.
