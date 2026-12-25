# Maclock Troubleshooting

Use this guide when an assembled Maclock does not start or behave as expected.
For normal operation, see the [User Manual](manual.md).

## Hardware diagnostics

Open **System > Tools > Diagnostics** to view Clock, Alarm, floppy, encoder,
touch, charging, I²C, Wi-Fi, and RTC status.

| Tools | About |
| --- | --- |
| ![System Tools page](img/manual/tools.png) | ![Maclock About page](img/manual/about.png) |

![Hardware Diagnostics](img/manual/diagnostics.png)

## Startup diagnostics

Clock startup expects:

| Address | Device |
| --- | --- |
| `0x18` | ES8311 audio codec |
| `0x38` | FT6336 touchscreen |
| `0x40`, `0x47`, or `0x50` | HTU2x or BMP580/BMP581 weather sensor |
| `0x68` | DS1307 or DS3231 real-time clock |

| Successful detection | Missing-device diagnostic |
| --- | --- |
| ![All plugin icons detected](img/clock_booting.jpg) | ![Red missing-plugin icon](img/clock_booting_error.jpg) |

A red module indicates a missing peripheral, not a request to erase flash.
Check wiring and serial detection at 115200 baud. Rotary navigation works
without touch; Mini vMac requires the touchscreen.

## Web panel reports 403

On the clock choose **System → Wi-Fi → Web: 5 min**. This temporarily
authorizes all clients on the trusted LAN. [Access details](docs/local-access.md).

## Interrupted restore, update or mount failure

Follow the [non-destructive recovery order](docs/RECOVERY.md#if-something-goes-wrong).
Do not reset or upload the filesystem before preserving personal files.

## Missing-disk pictures alternate forever

Clock startup is waiting for the floppy lever. Check its connection and
activate it.

## A plugin icon is red

An expected I²C device did not respond. Check power, ground, SDA/SCL, and the
addresses in [Startup diagnostics](#startup-diagnostics). Correct the failed
connection and restart Maclock.

## Touches land in the wrong place

Repeat the
[four-point touchscreen calibration](manual.md#calibrate-the-touchscreen).

## Mini vMac does not start

Confirm that:

- Emulator was selected from **System > Start**.
- `vMac.ROM` is a compatible 128 KiB Macintosh Plus ROM.
- `disk1.dsk` is present.
- Disk image names are contiguous: `disk1.dsk`, `disk2.dsk`, and so on.

## Images or sounds are missing

Check the selected project and try **Refresh Assets** first. A firmware-only
USB upload does not install project files. A filesystem upload replaces user
media, so consult the [recovery matrix](docs/RECOVERY.md) before attempting it.

Run `node scripts/audit_littlefs_assets.mjs` before rebuilding LittleFS. It
reports missing static, weather, and I2C module project assets without deleting
anything. PlatformIO package-install messages can be noisy on a fresh machine;
the relevant result is the final build status.

## The loading screen falls back to the legacy boot view

The selected loading project could not be loaded. Confirm that
`/loading/<id>/loading.json` uses the `maclock-loading-screen` version-1 format
at 304x224, and that every referenced PNG is in the same project directory.
Supported static layers are rectangles, circles, lines, text, and images.

For dynamic I2C modules, use one image with `id` `module`, template
`plugin_{i2c}.png`, and `next_module_x`/`next_module_y` spacing. Provide the
project-local `plugin_0x18.png`, `plugin_0x38.png`, weather-address, and
`plugin_0x68.png` assets as needed; unavailable hardware is shown in red. A
project sound must be an existing absolute LittleFS path without `..`, with a
valid volume. Rebuild and upload LittleFS after changing source `data/`.

If the selected project is missing or invalid, Maclock tries the first valid
loading project and then the legacy boot view.

## The Loading Screen Editor list is empty in the simulator

Start with a separate empty `--state-dir` to distinguish a profile problem
from a missing project. Copy the original profile before `--reset-state`:
that option destroys its preferences, EEPROM, writable disks and overlay.

On Windows, run the executable and all CMake commands from the MSYS2 UCRT64
shell. The plain MSYS shell selects the wrong compiler/runtime. Simulator state
is under `%LOCALAPPDATA%\Fensoft\Maclock Simulator`; `--reset-state` refuses
profile, drive, temporary, source-data, and junction roots.

If Windows has no audio endpoint, the simulator reports muted local output and
continues with timed silent playback. This is expected on headless CI systems.
Run `windows-ucrt64-release` for normal use. The Debug target is intentionally
unoptimized and may make the interface slow enough to underrun audio.

## Localized custom-face text is clipped or shows a bad degree unit

Check each custom project's `{tr.*}` entry for the active language and leave an
appropriate width for longer translations. Use the supported degree text emitted
by `{temperature_unit}` rather than substituting an unsupported glyph. Changing
**Show Seconds** or the 12/24-hour setting rebuilds the active custom face so
conditional and time-dependent content can update.

## Backing up before filesystem changes

Use the control panel's configuration export/import workflow and verify that an
export can be imported successfully. Archives include settings, clock faces, loading projects, slideshow photos,
downloaded media, Mini vMac ROM and root disk images.
Still make a separate host backup of emulator disks before filesystem upload,
because a new LittleFS image can replace mutable media.

## The date resets to 2000

The RTC was not detected, initialized, or retained time. Check the RTC, backup
battery, I²C wiring, and address `0x68`, then set the date again.

## The web control panel does not open

Confirm Wi-Fi is connected, use the IP shown in Diagnostics, and ensure the
phone or computer is on the same local network. The panel is unavailable
during Wi-Fi setup and Mini vMac operation.
