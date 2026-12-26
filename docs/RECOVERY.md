# Updating and recovering Maclock

**Before the first paired OTA on older firmware**, install the recovery-aware
firmware alone on the supported dual-slot layout, boot it and verify it before
installing any release that also changes assets. Read [OTA migration](OTA-BRIDGE.md).
The old application cannot reverse an asset transaction it does not understand.
Do not repartition or erase NVS as a recovery shortcut.

## Choose the operation

| Operation | What changes | Credentials | Restart and recovery |
|---|---|---|---|
| USB firmware only, same layout | Application and build-supplied boot metadata; no filesystem image | Retained without erase | Restart; keep a known-good firmware copy. Do not rely on OTA rollback for a USB flash. |
| USB filesystem upload | Replaces the entire shared LittleFS volume, including disks, ROM, sounds, photos and projects | Separate NVS normally retained | Back up first. Restart and restore user files. No filesystem rollback. |
| Full OTA | Stages verified changes, writes inactive application slot and activates matching assets on boot | Retained | Restart. The new image must pass local health checks. Previous files are retained until confirmation on bridge-aware versions. |
| Refresh Assets | Stages missing/changed release files only. Does not install firmware or sweep unrelated paths. | Retained | Restart to apply. An unsuccessful download needs a retry; an interrupted activation replays locally. |
| Manual firmware upload | Writes the inactive application slot, not LittleFS | Retained | Choose the [signed Maclock UF2](SIGNED-UPDATES.md) in the web panel. Version 2.0.0 and later reject raw BIN uploads. The new slot is selected only after the complete request passes validation. Restart after confirmation; a cancelled or invalid upload can be retried. |
| Configuration restore | Applies only selected settings (including calibration) and media. Matching paths are replaced; absent files are kept. | Passwords not imported; a different SSID may require setup | Wi-Fi can reconnect. A failed restore rolls back; restart to retry incomplete rollback. |
| Simulator reset | Deletes the selected simulator profile's preferences, EEPROM and writable overlay, not hardware or repository data | Profile credentials lost | Copy the profile first. Prefer a separate empty state directory for diagnosis. |
| Full flash erase / factory reprovisioning | Erases settings, calibration, boot metadata and all files | Lost | Last resort only. Requires complete reinstallation and separate backups. Not a normal update. |

## Restore only what you need

Unlock [Web access](local-access.md) on a trusted LAN. Treat the ZIP as
private: it may include licensed media, disk contents, Wi-Fi network names
and MQTT usernames. Select the ZIP, uncheck unwanted groups and preview.
Changing the selection requires another preview. Cancel to leave the clock
unchanged. Confirmation sends the ZIP again; keep the original file available.

| Selection | What happens on confirmation |
|---|---|
| Settings | Applies preferences, alarms, touch calibration and any included non-secret MQTT preferences. No Wi-Fi or MQTT password is imported. If an existing MQTT password would be reused with a different broker identity, exclude settings or clear the saved password first. |
| Sounds, clock faces, loading screens, slideshow photos | Adds or replaces selected files by path, including project assets. Unlisted files stay in place. Restoring settings alone does not install missing sounds or projects. |
| Floppy disks, ROM | Replaces only the selected kinds and matching names. Keep an independent copy of irreplaceable files. |
| Unchecked or absent media | No staging or replacement. Older v2 backups without MQTT leave that configuration intact. |

Preview checks each selected project and its image references against both
the archive and retained files, regardless of ZIP order. A count of zero means
the category was selected but has no entries; unchecked categories have no
count. Neither deletes files. Empty project PNGs are rejected. An unavailable
selected project is a warning, not a reason to block settings-only restore:
include its category or restore its files separately to make it usable. The estimate
is not a reservation: import repeats validation and recalculates free space.
If an asset update is waiting for restart, you can still export and preview,
but cannot restore clock faces or loading screens until after restart.
A selected file cannot replace a directory or be used as a parent folder
for another file. Resolve the name conflict or exclude that category.
The limit is 256 entries including the configuration (at most 64 KiB).
If space is tight, restore fewer groups rather than deleting the only copy.

### Older projects with long translations

An installed project can still run if the requested language (or its English
fallback) fits. Switching languages may expose an oversized label. Saving a
project or restoring its files checks **all five languages**: after translation,
each clock text variant must fit in 191 UTF-8 bytes and each loading label in
159. Count the whole template, not just the translated word.

Keep the original ZIP. If preview rejects an older project, uncheck its category
and preview again to recover the other groups without replacing installed
projects. Shorten the affected text in a copy of the project, including any
random variants, then save it with the editor and verify the preview before
switching languages. Keep its images alongside the project.

## If something goes wrong

1. Keep power stable. Note the running version, message and free space.
   Check **System → Tools → Diagnostics** and serial output at 115200 baud.
2. While the clock is reachable, use [local maintenance access](local-access.md)
   to export a ZIP. Keep the ZIP private. Make independent copies of irreplaceable
   disk images and edited projects. Check the ZIP's CRC and contents off-device.
3. For an absent project, check its selection, JSON and local images. Use
   **Refresh Assets** for missing built-ins. An edited file is deliberately
   preserved, not repaired: export it before choosing to replace it.
   During the update, Software Update shows how many local projects were
   kept because of conflicts. Each affected project counts once, regardless
   of how many files differ. The serial log identifies the conflicting paths.
   A new check or upload resets these operation-specific counts.
4. After a power cut, restart once and allow local recovery to finish before
   editing files. An incomplete download is discarded, not resumed against a
   different release. Retry explicitly. If a standalone refresh cannot activate
   a verified file, Maclock records the rollback direction and restores the
   previous files. A second interruption continues that rollback. Do not
   remove hidden transaction files.
5. If the mount or rollback still fails, stop writing to the volume. Preserve
   flash before repair. Do not format, upload a filesystem or reset the profile
   in an attempt to rescue its only copy of user data.

For testing use a spare board or isolated simulator profile, never a personal
disk. Verify the running and asset versions, one alarm, the selected face,
touch/rotary input and disk contents after recovery. Physical power cuts,
bootloader rollback, display colors and audio require hardware verification.
