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

## Notification center

The eight most recent accepted MQTT notifications and beacons are kept in
RAM, newest first. Include `"priority":"high"` in the usual notification JSON
(or in `data`) to flag an important entry with **!**. Priority is visual:
it does not bypass quiet hours, alarms, or the existing delivery order.

Open the Inbox page on Maclock Plus. Use −/+ to browse; * marks unread
entries. Marking one read on the clock or in the panel does not dismiss a
live alert. OK and remote dismissal also mark it read; expired beacons stay
unread until reviewed. A restart, disabling MQTT or switching brokers
clears history. The panel requires Web access, including for history reads.

## Home Assistant dashboard

Use a Home Assistant MQTT switch or automation with **plain state** and
**ON/OFF commands**. For example, assign slot 1 to `kitchen/lamp/state`,
then add a dashboard tile named Kitchen using slot 1 and command topic
`kitchen/lamp/set`. Leave the command topic empty for a read-only sensor.
The clock and panel show actual received state, never an optimistic update.

Save up to four tiles. On the clock, use the middle button to cycle through
them. The left/right buttons on the first row send ON/OFF. These commands
are QoS 0, non-retained, never queued for later delivery. A successful send
does not confirm the appliance changed state. The Web access window must
be open to send from the panel. Keep commands limited to noncritical devices.

## Floppy webhooks

Configure insert and remove URLs separately. A debounced edge queues one
JSON POST, either `{"event":"insert"}` or `{"event":"remove"}`, in addition
to the existing local action. The **Send test** buttons really send that
event. Boot and return from unavailable states do not synthesize edges.
The panel shows the last HTTP status, not a response body. There are no
automatic retries; at most four pending edges wait up to 15 seconds for
the worker. Changing a destination discards its pending edges, not a
request already in flight.

URLs are write-only. Leave blank to keep, or check Clear and save to remove.
Use a DNS name or IPv4, optional port and a slash before any query, up to 384
ASCII bytes. No userinfo, raw @, fragments or redirects. Prefer HTTPS with a
publicly trusted certificate. Plain HTTP is for trusted LANs only; the LAN
panel itself is HTTP, so avoid bearer secrets on shared networks. No URLs
are included in panel responses, logs authored by this integration or backups.
During an active request emulator launch, OTA and archive transfers wait or
return busy; normal display, input and alert processing continue.

## Calendar (iCalendar)

Paste a direct HTTPS .ics URL in Calendar and set the signed UTC offset in
minutes for the clock's local time (e.g. +120 in Paris in summer). Open
Calendar in Maclock Plus and use −/+ for the next eight events. Dates alone
mean all day. Times ending in Z use the configured offset. Floating and TZID
times are interpreted as already local. Adjust the offset for DST; there is
no timezone database. Use an expanded calendar rather than RRULEs. Cancelled
and expired events are skipped; explicit DTEND keeps ongoing events visible.
The calendar requires a valid clock.

The clock fetches a directly served, uncompressed UTF-8 feed up to 48 KiB
when configured and every 30 minutes while available. No redirects, login
pages or extra downloads. The same write-only URL rules as webhooks apply.
Clear the saved URL to stop polling and forget the cached items. Changes
invalidate in-flight results. A failed refresh retains the last successful
in-memory list with **!** on the clock; the panel shows fetch status.

## RSS and Atom headlines

Save up to two direct RSS or Atom URLs in the two Headlines panes. Open
the RSS page on the clock; −/+ browse the first eight titled entries
in publisher order, and the middle button switches feeds. Publication
dates are shown as supplied. The panel lists each feed independently.

Use small UTF-8 feeds (48 KiB maximum). Fetch cadence and private URL
handling are the same as Calendar. Titles are plain text, capped at 128
bytes. CDATA, common XML escapes and numeric character references are
supported. No DTDs, external entities, linked pages, pictures or media
are fetched. This is a headline reader, not an HTML renderer.
