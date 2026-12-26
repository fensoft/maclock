# Building Maclock

This guide covers hardware assembly, wiring, firmware preparation, and
flashing. See [README.md](README.md) for the software manual and operating
instructions.

## Safety

- Disconnect USB power and any battery before opening, cutting, soldering, or
  rewiring the device.
- Wear eye protection when cutting plastic and provide ventilation while
  soldering.
- Insulate every joint, remove loose wire strands, and check for shorts before
  applying power.
- The display flex and its solder pads are fragile. Work slowly and support the
  cable while soldering.

## Parts And Tools

The recommended controller/display is the
[2.8inch ESP32-S3 Display](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display).

The completed clock also uses:

- A Maclock enclosure and its original front controls.
- A 3.3 V-compatible DS1307 or DS3231 RTC.
- A 3.3 V-compatible HTU2x or BMP580/BMP581 weather sensor.
- A discrete touch sensor for wake and emulator mouse clicks.
- Hookup wire and a roughly 10 cm display-wire extension.
- A USB extension/breakout that fits the enclosure.
- Soldering and desoldering tools, a multimeter, cutters, and opening picks.

| RTC and weather-sensor modules | USB connector parts |
| --- | --- |
| ![HTU2x and RTC modules used by Maclock](img/step0_requirements_devices.jpg) | ![USB connector parts used by Maclock](img/step0_requirements_usb.jpg) |

## Electrical Connections

All external devices share **GND** and must be compatible with 3.3 V logic.
Pin assignments are defined by `platformio.ini`.

| Component | GPIO |
| --- | --- |
| Encoder CLK | GPIO 14 |
| Encoder DT | GPIO 21 |
| I²C SDA | GPIO 16 |
| I²C SCL | GPIO 15 |
| Touch Sensor (red wire) | GPIO 2 |
| Floppy Switch | GPIO 47 (SD connector pad 2) |
| Alarm Button | GPIO 40 (SD connector pad 3) |
| Clock Button | GPIO 48 (SD connector pad 1, exterior) |

The I²C bus is shared with the onboard ES8311 audio codec (`0x18`) and FT6336G
touch controller (`0x38`). Supported external devices are:

| Address | Device |
| --- | --- |
| `0x40` | HTU2x temperature/humidity sensor |
| `0x47` or `0x50` | BMP580/BMP581 pressure/temperature sensor |
| `0x68` | DS1307 or DS3231 real-time clock |

## Physical Assembly

### 1. Open The Enclosure

Disconnect all power. Work opening picks around the enclosure seam and separate
the front carefully so the original wiring is not pulled or cut.

<p align="center">
  <img src="img/step1_open.jpg" alt="Opening the Maclock enclosure with picks" width="520">
</p>

### 2. Make Room For The Display

Remove only the internal plastic supports that interfere with the new display.
Dry-fit the panel repeatedly and keep the exterior bezel intact.

<p align="center">
  <img src="img/step2_cut.jpg" alt="Maclock front housing after trimming the internal display supports" width="520">
</p>

### 3. Extend The Display Connection

Separate the LCD from the controller board carefully. Desolder the display
connection, add a roughly 10 cm wire extension, and reconnect each conductor in
the same order. Check every line for continuity and adjacent-pin shorts.

<p align="center">
  <img src="img/step3_screen.jpg" alt="Display and controller board joined by an extended wire harness" width="520">
</p>

### 4. Connect The I²C Bus

Connect the external sensor and RTC bus to SDA GPIO 16 and SCL GPIO 15, with
3.3 V and ground as required by the modules. Keep the leads short and secure
them so enclosure movement cannot stress the board pads.

<p align="center">
  <img src="img/step4_i2c.jpg" alt="I2C wiring soldered to the ESP32-S3 display board" width="520">
</p>

### 5. Reuse The Original Controls

Connect the original front-control board to the encoder and button GPIOs. Route
and secure the wires so the mechanism and case screws cannot pinch them.

<p align="center">
  <img src="img/step6_buttons.jpg" alt="Original Maclock control board wired for the ESP32-S3" width="520">
</p>

### 6. Connect The Switch Inputs

Wire the floppy, alarm, and clock inputs to the SD-connector pads listed in the
pin table. Confirm the pad numbering against the board before soldering.

<p align="center">
  <img src="img/step5_sd.jpg" alt="ESP32-S3 board wiring near the SD connector pads" width="680">
</p>

### 7. Install The USB Extension

Mount the USB connector where it remains accessible after assembly. Provide
strain relief, insulate the terminals, and verify polarity before connecting
the ESP32-S3.

<p align="center">
  <img src="img/step7_usb.jpg" alt="USB extension mounted inside the Maclock enclosure" width="680">
</p>

### 8. Arrange And Close The Case

Dry-fit the screen and boards, secure every module, and keep wiring clear of
case posts and the display. Test continuity once more before closing the
enclosure.

<p align="center">
  <img src="img/step99_close.jpg" alt="Maclock enclosure open for the final wiring check" width="520">
</p>

The rear USB connection remains accessible on the completed build.

<p align="center">
  <img src="img/final_back.jpg" alt="Rear view of the completed Maclock with USB connected" width="680">
</p>

## Firmware Preparation

1. Install Visual Studio Code.
2. Install the PlatformIO IDE extension.
3. Open this repository in Visual Studio Code and let PlatformIO initialize the
   environment.
4. Run `./prepare.sh` once in a fresh checkout.

`prepare.sh` downloads and extracts the Mini vMac source and applies the
tracked patches.

Standard builds never download emulator media on Wi-Fi connection. Supply
your own files through **Mini vMac Files** after granting [maintenance access](docs/local-access.md).
Use only ROMs and software that you are legally entitled to use.

The generated `src/minivmac/` tree, downloaded archives, ROM, and `disk*.dsk`
files are deliberately excluded from Git.

## Build And Upload

In PlatformIO:

- **PlatformIO: Upload** builds and uploads the firmware.
- **PlatformIO: Upload Filesystem Image** builds `data/` and uploads LittleFS.

Firmware and filesystem uploads are separate. Uploading firmware does not
update images, audio, ROMs, or disks. Uploading LittleFS can overwrite mutable
Mini vMac disks and their saved data, so preserve host-side backups before
using `uploadfs`.
Export a configuration archive and copy any emulator disks before a filesystem
operation; restore them only after the new filesystem is in place.

## LittleFS Contents

The `data/` directory is packaged into LittleFS:

- Built-in clock-face projects live at `/clockface/<id>/clockface.json` with
  their project-local PNG assets and optional catalog icon.
- Built-in loading projects live at `/loading/<id>/loading.json` with their
  project-local PNG assets. Root-level boot assets remain only as legacy
  fallback assets.
- Tracked fonts, shared UI images, weather icons, I2C plugin icons, and MP3
  effects support the normal interface and project templates.
- `vMac.ROM`, sequential `disk1.dsk`, `disk2.dsk`, and later images are mutable
  Mini vMac media; downloaded user media is also mutable.

Do not include personal media in release packages. Before any upload,
check the [operation and recovery matrix](docs/RECOVERY.md).

Mini vMac stops mounting disks at the first missing number. Keep disk names
contiguous.

Before making a filesystem image, audit all project references:

```sh
node scripts/audit_littlefs_assets.mjs
pio run -e lolin_s3 -t buildfs
```

The audit expands dynamic weather and I2C plugin templates and reports missing
or unexpected project assets. It never removes files.

## Build Validation

Run the relevant checks before release or filesystem validation:

```sh
(cd web/control-panel && npm test && npm run i18n:check && npm run build)
pio run -e lolin_s3
pio run -e lolin_s3 -t buildfs
cmake --build --preset macos-debug
# From an MSYS2 UCRT64 shell on Windows:
cmake --build --preset windows-ucrt64-release
ctest --preset windows-ucrt64-release
```

The web build validates translation coverage and regenerates the embedded
control-panel header. The desktop simulator uses a writable overlay rather than
modifying source `data/`.

## First Power-On Checks

Before closing the project:

1. Start the serial monitor at 115200 baud.
2. Confirm the ES8311 (`0x18`) and FT6336 (`0x38`) are present.
3. Confirm one supported weather sensor and the RTC are detected.
4. Test the encoder, Clock button, floppy switch, and discrete touch sensor.
5. Open Boot Options and perform the four-point touchscreen calibration.
6. Verify clock mode, MP3 playback, and the temperature/gauge display.
7. If Mini vMac files are installed, verify emulator boot, pointer motion,
   mouse clicks, and disk persistence.

See [README.md](README.md#troubleshooting) for software troubleshooting and
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for implementation details.

### Reproducing a build

Use PlatformIO Core 6.1.18 (the release workflow version), Node 22 and
`npm ci`. The library versions in platformio.ini match the validated firmware;
the desktop target uses the tagged revisions declared in CMake. The release and
desktop workflows compare the clean web header to the target-generated
header, verify the embedded gzip against its ETag and record the source
revision, lockfile, resolved web versions and HTML digest. Firmware reports
include the actual PlatformIO package versions; desktop reports include each
FetchContent tag and resolved Git commit. The two targets share LVGL 9.4.0
and ArduinoJson 7.4.3; display, audio and network backends are target-specific.
To generate these JSON reports locally after the automated checks:

```sh
pio pkg list -e lolin_s3 > build/platformio-list.txt
python3 scripts/build_evidence.py .pio/build/lolin_s3 --pio-list build/platformio-list.txt --output build/release-report/firmware.json
python3 scripts/build_evidence.py build/macos-debug --output build/release-report/mac.json
```

Compare `panel.htmlSha256` across systems independently of gzip packaging.
The Windows workflow uses `build/windows-ucrt64-debug` in the same command.

`prepare.sh` verifies Mini vMac 36.04 before extraction and stamps the ordered
patch inputs. For a stale or unstamped existing source tree, move it outside
`src` for inspection before preparing a replacement. No disks are downloaded.
LittleFS builds filter OS metadata from temporary inputs only. Local ROM and
disk files still enter a local filesystem image; do not distribute that image.

### Automated checks on macOS

Use Node 22.15 or later in the 22.x series, Python 3.12 and PlatformIO Core
6.1.18 as in CI. Keep Node on PATH during Python discovery: the revision
tests run the real editor publisher and HTTP client against the isolated
simulator. They reopen both project types after each injected write fault.
From the root of a prepared checkout:

```sh
(cd web/control-panel && npm ci && npm test && npm run i18n:check && npm run build)
node scripts/audit_littlefs_assets.mjs
cmake --preset macos-debug
cmake --build --preset macos-debug
ctest --preset macos-debug
for probe in tests/runtime/*.sh; do sh "$probe" || exit 1; done
export MACLOCK_SIMULATOR="$PWD/build/macos-debug/Maclock Simulator.app/Contents/MacOS/Maclock Simulator"
python3 -B -m unittest discover -s tests -v
pio run -e lolin_s3
pio run -e lolin_s3 -t buildfs
```

Without the simulator variable, discovery skips live panel and framebuffer tests.

The visual fixture injects one failed PSRAM allocation at a time into the
clock view (three storage arrays and ten departure-board variant tables),
then compares the recovered frame with the reference. The desktop HAL also
tests capability filtering and retry. These tests do not model fragmentation.

Run `python3 -B -m unittest discover -s tests -k emulator_repeated -v` for
50 launches with a deliberately short synthetic ROM. The expected initialization
failure follows the real ROM wait, safe-exit and render shutdown paths. After
each return, the test checks the task count, non-silent PCM and remaining
capability-allocator blocks after warmup. This does **not** boot Mac OS,
measure ESP32 heap bytes, or exercise guest disk writes.

Run `python3 -B -m unittest discover -s tests -k test_alert_pcm -v` for the
alarm/timer priority and cancelled archive test. The alerts fixture counts
non-silent decoded PCM frames after each handoff without playing or saving
samples. It covers the actual upload abort callback, not a physical Wi-Fi
disconnect, codec, speaker or measured audio latency.

Run `python3 -B -m unittest discover -s tests -k rotary_seconds -v` to
exercise the panel → restart → encoder → restart → panel path for both
Continuous Seconds values. It starts the simulator without the FT6336 and
drives GPIO 2 and encoder counts, not direct LVGL events. The rotary self-test
changes preferences and only reopens a test profile marked by its Python
harness. The sessions and alerts fixtures require a new state directory.
Use the test commands above instead of pointing any fixture at a real profile.

For **disposable profiles only**, setting `MACLOCK_TEST_FREE_BYTES=512` at
simulator startup caps logical file growth to 512 bytes above the initial
merged volume. A write crossing the limit returns a short count. Deleting a
file releases space, and overwriting existing bytes is allowed. Unset the
variable for normal operation. This models payload size, not flash blocks,
wear or LittleFS metadata. Run the disk preservation and retry test with
`python3 -B -m unittest discover -s tests -k virtual_flash -v`.

The CTest target `maclock-power-cut` runs both the reset sweep and eight
two-upgrade sequences (1 → 2 → 3). The second update either commits or
returns to version 2. A simulated filesystem operation fails once in each
case; retries must converge without overwriting user files. The simulator
models the bootloader decision, not an actual change of firmware slots.

For the longer restore-interruption matrix, keep the same simulator variable
and run `python3 -B tests/restore_power_cuts.py --jobs 4`. Use `--trace-only`
for a reference pass without interruptions. The script starts only disposable
profiles, replays a normal restore and one with a late Wi-Fi write failure,
then terminates the process at each observed storage boundary. It boots
each interrupted profile twice and compares the exported settings, touch
calibration, media bytes and an unrelated sentinel. No USB board is involved.
The desktop-only cut hook requires both an explicit test environment variable
and a marker in the isolated profile. It models process loss between storage
operations, not torn flash writes or a physical power cut.

The fixture runner uses temporary data and profile directories. Use
[the runtime profiling guide](docs/runtime-profiling.md) for measurements and
[the recovery matrix](docs/RECOVERY.md) for the separate hardware checks.

### Isolated browser checks

With the simulator variable set, use Python Playwright and its Chromium
browser, or point `MACLOCK_CHROME` at a local Chrome executable. Run
`python3 -B tests/panel_browser.py -v` to navigate the real embedded panel
with the keyboard. The test starts a new browser and temporary simulator
profile, blocks requests outside its loopback origin, and previews a synthetic
backup without applying it. It also checks launcher and window widths
for the five locales at 320 and 360 CSS pixels, with reduced motion enabled.
The browser test needs Playwright only for this opt-in run; the web panel
does not include a browser automation dependency.

### Localized settings screenshots

With `MACLOCK_SIMULATOR` set and Pillow installed, use
`python3 -B scripts/capture_manual_localized.py --simulator "$MACLOCK_SIMULATOR"`
to refresh the 19 configuration pages in each of the five manuals. Pass
`--output build/manual-preview` to review them outside the tracked image
directory. The headless fixture uses a fixed date, stepped animations and
synthetic emulator files. It does not operate the interactive window.

### Compare release packages

Run from the root with two local manifests produced by the packager:

```sh
python3 -B -m scripts.release_report dist/release/v1.8.1/maclock-lolin-s3-update.json \
  --previous dist/release/v1.8.0/maclock-lolin-s3-update.json
```

Omit `--previous` for absolute sizes. The Markdown summary and JSON details
under `build/release-report/` show the OTA slot margin, firmware and ZIP size
deltas, and asset paths added, changed or absent in the new package. The
comparison uses digests, so equal-length replacements are visible. It does
not estimate real LittleFS free space or instruct the updater to remove files.

Release CI compares with the latest public release manifest when available,
without fetching a prior firmware or filesystem image. The report is a
separate validation artifact, not part of the five published release files. See [signed updates](docs/SIGNED-UPDATES.md) for the tag-only signing step.
