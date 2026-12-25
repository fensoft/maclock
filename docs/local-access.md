# Local maintenance access

On hardware open **Configuration → System → Wi-Fi → Web: 5 min** with
touch or the rotary control. This grants access to **all clients on the
trusted LAN** for five minutes. Tap **Lock Web** to end it early. The
window closes on server shutdown or reboot; an admitted multipart request
can finish. This is a physical approval window, not per-client authentication
or encrypted transport. Do not expose HTTP to the internet or guest networks.

Backup export/import, emulator file reads/writes, firmware upload, update
installation, restart, image revision cleanup and MQTT credential changes are locked by default.
Other controls, including time, alarms, face editing, sound and diagnostics,
remain available. The provisioning portal is separate. The simulator binds
only to loopback; use MACLOCK_TEST_LOCK_PANEL=1 for locked-mode tests.

Use **Mini vMac Files** to supply a ROM and disk you have permission to use.
A missing file no longer starts an unsolicited network transfer. Custom
firmware with independently verified 64-hex-character string macros
MACLOCK_ROM_SHA256 and MACLOCK_SYSTEM7_ZIP_SHA256 can explicitly request
POST /api/minivmac/provision inside the window. Those legacy downloads are
not confidential; the pins must come from trusted originals. The ZIP is
checked before extraction. No existing ROM or disk is replaced by provisioning.

In the clock face or loading screen editor, **File → Review unused images**
previews up to 16 unused editor revisions of the selected saved project.
Wait 30 seconds after uploading revision images. Confirm the named files to
delete them permanently, or cancel to keep everything. Repeat for more batches.
Both preview and deletion require Web access. Each deletion rechecks the saved
project; protected, invalid or incomplete projects are excluded. Other PNGs,
including assets with arbitrary names, are never swept.
