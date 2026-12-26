# Maclock Plus

[Guide en français](MACLOCK-PLUS.fr.md) · [Network integrations](NETWORK-PLUS.md)

Open **Maclock Plus** in the local web panel. Settings are opt-in. The new
preferences use a separate namespace and are not part of legacy backup v3.

## Navigating the clock

Tap the face background or its lower-right corner to reveal Previous, All and
Next. The arrows cycle through usable favorites; All includes every usable app.
The clock face is never part of that cycle. Tap outside the window (menu bar
or margin), use the top-left close box or press Clock to return to the face.
Alarm still opens the alarm and timer editor.
Without touch, use Configuration → System → Tools → Apps with the rotary selector.

In the web panel, Appearance → App order and favorites sets order, wheel browsing,
the shortcut duration and idle timeout (zero disables automatic return). Missing
data hides apps without discarding preferences. Home requires a connected MQTT
broker and a populated tile; OFF and 0 are values. Empty feeds, an empty inbox,
an unset countdown and empty city lists are skipped. History requires two
consecutive samples; Forecast needs three hours of pressure measurements.

In the face editor, set a layer's tap action or add an invisible zone. The
topmost visible action wins, except in the 40 × 44 lower-right navigation area.
Unavailable actions reveal shortcuts instead. Older faces need no migration.
Timers run independently and support pause, resume and reset in the app.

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

Open **All → Pomodoro** from the face. Start, pause and
reset a focus cycle on the clock, or configure work, rest and target count
in the web panel. Saving resets the session. Stages advance by elapsed time,
including while alerts take priority. Sessions do not survive restart.

## World clock

Set up to four city names and signed offsets in minutes from Maclock local time.
Use **Next** to bring a city to the top. This works offline; adjust offsets when
cities change daylight saving time on different dates.

## Countdown

Choose a label and target date in the clock’s local time. The app shows days
and hh:mm:ss only with valid time. The target persists on restart and stops
at zero. Clear both fields and save to remove the target.

## Display palettes

Classic preserves RGB565. Negative, amber, green phosphor and grayscale paper
are applied at flush time except in Macintosh apps. They never alter saved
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

Choose up to 12 MP3s from `/jukebox/` in playback order, or leave the list
empty to play all readable MP3s under that directory, including subfolders.
System effects and `/downloaded/` are excluded. The app is hidden when no
track is available. For the simulator, put files in `data/jukebox/` and restart.
Use the clock’s Jukebox page to play, stop, skip or go back.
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
304×224 RGB565 image twice per second. **Auto** selects the largest whole
scale that fits the width (1×, 2× or 3×). Larger manual zooms scroll instead
of resampling the image. As soon as the first frame appears, tap the screen or
send a brief **Touch**, **Alarm** or **Clock** press. Touch represents the
top sensor, not the touchscreen. Drag the dial, scroll over it or press − / +
to turn the encoder. Local input wins. Calibration requires the physical
Clock button. The preview is unavailable in Mini vMac,
the Wi-Fi access page, setup, transfers and calibration. The PSRAM buffer is
released after five seconds without requests. Only use on a trusted LAN;
the five-minute maintenance grant covers all connected clients.
