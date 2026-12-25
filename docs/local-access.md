# Local maintenance access

On hardware open **Configuration → System → Wi-Fi → Web: 5 min** with
touch or the rotary control. This grants access to **all clients on the
trusted LAN** for five minutes. Tap **Lock Web** to end it early. The
window closes on server shutdown or reboot; an admitted multipart request
can finish. This is a physical approval window, not per-client authentication
or encrypted transport. Do not expose HTTP to the internet or guest networks.

Backup export/preview/import, emulator file downloads/uploads, firmware upload, update
installation, restart, image revision cleanup and MQTT credential changes are locked by default.
Other controls, including time, alarms, face editing, sound and diagnostics,
remain available. The provisioning portal is separate. The simulator binds
only to loopback; use MACLOCK_TEST_LOCK_PANEL=1 for locked-mode tests.

For a shared installation, see the [individual access decision](#individual-access-decision)
below. **There are no accounts in the firmware.** The emulator file list,
unlike file contents, is available while locked.

Use **Mini vMac Files** to supply a ROM and disk you have permission to use.
A missing file no longer starts an unsolicited network transfer. Custom
firmware with independently verified 64-hex-character string macros
MACLOCK_ROM_SHA256 and MACLOCK_SYSTEM7_ZIP_SHA256 can explicitly request
POST /api/minivmac/provision inside the window. Those legacy downloads are
not confidential; the pins must come from trusted originals. The ZIP is
checked before extraction. No existing ROM or disk is replaced by provisioning.

In these custom builds only, use `POST /api/minivmac/provision/cancel` during
the maintenance window to request cancellation. Stopping the panel also
requests cancellation. A 202 acknowledges the request, not instantaneous
cleanup: an in-flight network call can take time and an already admitted
rename may finish. Wait for `provisioning: false` on `GET /api/minivmac/files`
before retrying or uploading. Files already installed remain intact. Standard
builds and the simulator expose neither provisioning POST route.

In the clock face or loading screen editor, **File → Review unused images**
previews up to 16 unused editor revisions of the selected saved project.
Wait 30 seconds after uploading revision images. Confirm the named files to
delete them permanently, or cancel to keep everything. Repeat for more batches.
Both preview and deletion require Web access. Each deletion rechecks the saved
project; protected, invalid or incomplete projects are excluded. Other PNGs,
including assets with arbitrary names, are never swept.

## Individual access decision

**Design study, not a deployed feature.** Keep direct HTTP only on a trusted
private network. For multiple users who cannot all be trusted with maintenance,
prefer an HTTPS gateway with individual accounts **and** the existing physical
approval. If clients can reach the clock directly, the gateway cannot enforce
anything. In that case do not represent the installation as multi-user secure.

| Option | What it provides | Limitation |
|---|---|---|
| Current physical window | No provisioning, works offline | Any reachable client can act during the window; no attribution |
| PIN or token over the existing HTTP server | A prompt in the browser | Exposes a reusable secret in transit; reject this option |
| Individual accounts and HTTPS on the board | Standalone enforcement | Requires certificate provisioning, account recovery, revocation and measured RAM during uploads and audio |
| HTTPS gateway and an isolated device network | Individual revocation without storing user credentials on the clock | Extra host; final HTTP hop still requires a trusted isolated network |

### Proposed gateway policy

Allow only the gateway to reach the station HTTP port, including over IPv6.
Keep the setup portal separate. Authenticate at the gateway before forwarding
any body; strip cookies, authorization and client-supplied identity headers.
Use per-user sessions with secure, HTTP-only, same-site cookies, expiry,
logout and revocation. Check the exact origin and a CSRF token for changes.
Do not cache private responses or log bodies, credentials or query values.
Log account ID, time, route name and result at the gateway only.

| Request | Minimum proposed role | Physical window today |
|---|---|---|
| Panel, clock status, appearance catalog | Viewer | No |
| Alarms, timer, display preferences, clock and loading projects, sounds and photos | Operator | No |
| Runtime diagnostics, file inventory, update check/dismiss | Maintainer | No |
| Backup export, preview and restore; Mini vMac download, upload and optional provisioning | Maintainer | Yes |
| Firmware upload, install and reboot; MQTT settings; review/delete unused revisions | Maintainer | Yes |
| Unclassified method or route | Deny | Do not assume a device check |

Roles inherit the rows above them. Match explicit method/path pairs, not
prefixes. Filter the UI for convenience only; enforcement must be server-side.
The [firmware gate](../src/control_panel_routes.cpp) remains authoritative:
no remote unlock, no retry after a denial, no replay of uploads. Stream
approved transfers without disk buffering. A transfer admitted on its first
multipart callback may finish after the five minutes expire; the next one
must be approved again.

### Evidence and acceptance criteria

The [locked simulator test](../tests/test_configuration_backup.py) checks
ordinary state reads and denials for sensitive requests, including all four
multipart routes in the standard build. It does **not** test a gateway.
Before adopting the proposed deployment, use two independent accounts and
synthetic media on a separate test network:

1. Verify only the gateway can reach the device. Confirm an anonymous client
   cannot read the panel and a viewer cannot edit a timer.
2. With the window closed, a maintainer can read status but cannot export.
   Open it physically: the maintainer can export and the viewer still cannot.
3. Revoke one session and verify its next request is denied while the other
   user remains signed in. Verify a foreign-origin form cannot submit changes.
4. Lock during a synthetic upload, check the admitted transfer and reject the
   next one. Restart the board and confirm it is locked. Stop the gateway:
   local controls must still work without exposing an alternate HTTP path.
