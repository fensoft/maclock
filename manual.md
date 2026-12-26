# Maclock User Manual

**English** · [Français](manual.fr.md) · [Español](manual.es.md) ·
[Deutsch](manual.de.md) · [Italiano](manual.it.md)

This manual explains how to use Maclock. For assembly and installation, see
the [Build Your Own guide](BUILD.md).

## 1. Meet Your Maclock

Maclock has a touchscreen, a rotary control, two front buttons, a top touch
sensor, and a floppy lever.

| Control | Clock | Macintosh emulator |
| --- | --- | --- |
| Rotary control | Change brightness, or move through menus when the touchscreen is unavailable | Change brightness |
| Clock button | Open Configuration, dismiss an alarm, or wake the screen | Enter |
| Alarm button | Open Alarms and Timer, snooze an alarm, or wake the screen | Escape |
| Clock + Alarm | Open Configuration | Leave the emulator safely |
| Touchscreen | Use menus and move the pointer | Move the pointer |
| Top touch sensor | Temporarily use full brightness or snooze an alarm | Press the mouse button |

### Using Maclock without a touchscreen

Maclock can still operate as a clock when its touchscreen is unavailable.

- Turn the rotary control to move the blinking selection through a menu.
- Touch the top sensor to activate the selected item.
- On the clock and screensavers, the rotary control changes brightness.
- The Clock and Alarm buttons keep their usual shortcuts.
- Calibration and the Macintosh emulator remain unavailable until the
  touchscreen is reconnected and Maclock is restarted.

![Rotary focus shown around the selected General button](img/manual/touchless-focus.png)

## 2. Getting Started

1. Connect Maclock to power.
2. Insert the floppy when the alternating floppy symbols appear.
3. Wait while Maclock starts.
4. The selected clock face appears.

| Configuration | Macintosh clock |
| --- | --- |
| ![Configuration section hub](img/manual/configuration-hub.png) | ![Normal Macintosh clock face](img/manual/clock-macintosh.png) |

If Maclock shows a warning during startup, restart it once. If the warning
returns, see [Troubleshooting](TROUBLESHOOTING.md).

## 3. Configuration

Press **Clock** from the normal clock to open Configuration. You can also hold
Clock while connecting power.

Configuration is divided into four sections:

- **General** — language, regional choices, date, and time.
- **Display** — clock faces, appearance, screensavers, and night mode.
- **Sound** — hourly chimes, sounds, volume, and quiet hours.
- **System** — startup choice, Wi-Fi, updates, tools, and About.

Use **Sections** to return to the section chooser. Use **Exit** to return to
the clock.

### Choose what starts

1. Open **System**, then **Start**.
2. Select the large **Clock** or **Emulator** button to open it now.
3. Select **Boot: Clock** or **Boot: Emulator** to choose what Maclock opens
   automatically next time.

| Brightness at startup | Startup choice |
| --- | --- |
| ![Brightness startup preferences](img/manual/preferences.png) | ![Clock or emulator startup selection](img/manual/start-mode.png) |

You can also choose whether Maclock starts at the previous brightness, its
lowest visible brightness, or full brightness.

## 4. Language, Region, Date, and Time

### Language

Open **General > Language**, then choose English, Français, Español, Deutsch,
or Italiano. Maclock remembers your choice.

The selected language is used by the device, web control panel, built-in clock
faces, loading screens, and weather labels. Custom clock-face and loading-screen
projects can also use their translated text entries. Product names remain
unchanged.

![Language selection](img/manual/language.png)

### Regional choices

Open **General > Regional** to choose:

- The order of day, month, and year.
- 12-hour or 24-hour time.
- Celsius or Fahrenheit.

![Regional date, time, and temperature choices](img/manual/regional.png)

### Set the date and time

1. Open **General > Date / Time**.
2. Select the part you want to change.
3. Use **-** and **+**. Hold either button to repeat.

![Date and time editor](img/manual/date-time.png)

## 5. Clock Faces and Display

Choose a built-in or custom face under **Display > Clock Face**. Press
**Next** for **Face Settings**. You can change the animation speed, blinking
colon, continuous seconds movement and whether seconds appear. The effect
depends on the selected face. In a custom project, **Show seconds** also
controls layers that depend on this setting.

| Clock Face | Face Settings |
| --- | --- |
| ![Clock Face](img/manual/clock-face.png) | ![Face Settings](img/manual/face-style.png) |

| Macintosh | Compact |
| --- | --- |
| ![Macintosh display mode](img/manual/clock-macintosh.png) | ![Compact display mode](img/manual/clock-compact.png) |

| Analog | Flip |
| --- | --- |
| ![Analog display mode](img/manual/clock-analog.png) | ![Flip display mode](img/manual/clock-flip.png) |

| Odometer | Mac OS 8 |
| --- | --- |
| ![Odometer display mode](img/manual/clock-odometer.png) | ![Mac OS 8 display mode](img/manual/clock-macos8.png) |

Faces can use localized text and show a layer only when an alarm is active.
Preview changes in the editor without switching the clock to that face.

## 6. Screensavers

Open **Display > Screensaver** to choose what appears after Maclock has not
been used for a while.

![Screensaver settings](img/manual/screensaver.png)

| After Dark | Starfield |
| --- | --- |
| ![After Dark screensaver](img/manual/screensaver-after-dark.png) | ![Starfield screensaver](img/manual/screensaver-starfield.png) |

| Bouncing Mac | Matrix Rain |
| --- | --- |
| ![Bouncing Mac screensaver](img/manual/screensaver-bouncing-mac.png) | ![Matrix Rain screensaver](img/manual/screensaver-matrix-rain.png) |

| Pipes | Flying Clocks |
| --- | --- |
| ![Pipes screensaver](img/manual/screensaver-pipes.png) | ![Flying Clocks screensaver](img/manual/screensaver-flying-clocks.png) |

| Flying Toasters | Marquee |
| --- | --- |
| ![Flying Toasters screensaver](img/manual/screensaver-flying-toasters.png) | ![Marquee screensaver](img/manual/screensaver-marquee.png) |

| Digital Rain Clock | Mystify |
| --- | --- |
| ![Digital Rain Clock screensaver](img/manual/screensaver-digital-rain-clock.png) | ![Mystify screensaver](img/manual/screensaver-mystify.png) |

| Aquarium | Life |
| --- | --- |
| ![Aquarium screensaver](img/manual/screensaver-aquarium.png) | ![Life screensaver](img/manual/screensaver-life.png) |

| Maze | Error Parade |
| --- | --- |
| ![Maze screensaver](img/manual/screensaver-maze.png) | ![Error Parade screensaver](img/manual/screensaver-error-parade.png) |

| Rainy Window | Fireworks |
| --- | --- |
| ![Rainy Window screensaver](img/manual/screensaver-rainy-window.png) | ![Fireworks screensaver](img/manual/screensaver-fireworks.png) |

| Photo Slideshow |
| --- |
| ![Photo Slideshow screensaver](img/manual/screensaver-photo-slideshow.png) |

- Select **Play** beside a choice to preview it without changing your saved
  screensaver.
- Select **Random** to rotate between available screensavers.
- Select **Off** to disable automatic screensavers.
- Use the Screensaver application in the web control panel to add, view, and
  remove slideshow photographs.

## 7. Night Mode

Night mode can lower the brightness automatically and optionally turn off the
screen while keeping the clock and alarms active.

1. Open **Display > Night**.
2. Enable the schedule and choose its beginning and end.
3. Choose whether to dim the display or turn it off.

| Night schedule | Night behavior |
| --- | --- |
| ![Night mode schedule](img/manual/night-schedule.png) | ![Night mode behavior](img/manual/night-behavior.png) |

Touch the screen or top sensor, or press either front button, to wake the
display temporarily. Alarms and completed timers wake it automatically.

## 8. Alarms

### Set an alarm

1. Press **Alarm** on the clock.
2. Select **Alarm**, choose one of the eight numbered alarms, then select **Enabled**.
3. Set the hour and minute.
4. Choose a repeating schedule or a one-time alarm.
5. Optionally add a label.
6. Choose a sound and volume.
7. Optionally enable gradual volume and the sunrise display.
8. Select **Save**.

| Alarm or Timer | Select alarm | Set time |
| --- | --- | --- |
| ![Alarm and timer chooser](img/manual/alarm-timer-home.png) | ![Alarm selection](img/manual/alarm-selection.png) | ![Alarm time controls](img/manual/alarm-time.png) |

| Repeat days | Sound | Volume |
| --- | --- | --- |
| ![Weekly alarm days](img/manual/alarm-days.png) | ![Alarm sound selection](img/manual/alarm-sound.png) | ![Alarm volume](img/manual/alarm-volume.png) |

![Alarm save and cancel actions](img/manual/alarm-actions.png)

The alarm page shows the next scheduled alarm. Alarms due together ring
one at a time, in slot order. A one-time alarm turns itself off only when
its turn starts. Snoozing or dismissing it does not affect the other slots.

Alarms due while Configuration is open wait until you return to the clock.
An **Overdue** label means the scheduled minute has already passed. An
expired timer waits for any ringing and queued alarms. Mini vMac pauses alarm
checks; alarms whose entire scheduled minute passes there are not replayed.
Snoozes and the pending queue do not survive a power cycle.

When an alarm rings:

- Press **Alarm**, touch the top sensor, or select **Snooze 9 min** to snooze.
- Press **Clock** or select **Dismiss** to stop it.

## 9. Timer

1. Press **Alarm** on the clock.
2. Select **Timer**, then choose one of the three slots at the top.
3. Adjust the duration with **-10**, **-1**, **+1**, and **+10** (1–1440 minutes).
4. Tap **Label** to cycle through presets or set a custom name, sound and
   volume in the web panel.
5. Select **Start**. To stop just one timer, select its slot and tap **Stop**.

![Timer duration editor](img/manual/timer-editor.png)

Timers run independently. Clock faces with a countdown show the shortest
remaining time. Timers that finish together ring one at a time after any
queued alarms. Select **Dismiss** or press Clock or Alarm for each one.
Only the names, durations and sound settings survive a restart or backup;
running countdowns do not. MQTT and floppy shortcuts use Timer 1.

## 10. Hourly Chime

Open the pages under **Sound** to choose:

- No chime, an hourly chime, or a quarter-hour chime.
- The chime sound.
- The volume.
- Quiet hours during which no chime plays.

| Schedule | Sound | Volume | Quiet hours |
| --- | --- | --- | --- |
| ![Chime schedule](img/manual/chime-mode.png) | ![Chime sound](img/manual/chime-sound.png) | ![Chime volume](img/manual/chime-volume.png) | ![Chime quiet hours](img/manual/quiet-hours.png) |

## 11. Wi-Fi and Weather

Wi-Fi is optional. The clock, alarms, timer, and local temperature display
continue to work without it.

### Connect to Wi-Fi

1. Open **System > Wi-Fi**.
2. Select **Setup Wi-Fi**.
3. Scan the QR code with your phone and follow the displayed instructions.
4. Select your network and enter its password.
5. Enter your city and country for local time and weather.
6. Save, then return to Maclock.

| Wi-Fi settings | Setup QR code |
| --- | --- |
| ![Wi-Fi settings](img/manual/wifi.png) | ![Wi-Fi setup QR code](img/manual/wifi-setup-qr.png) |

Once connected, Maclock can set its time automatically, display online
weather, check for updates, and provide its web control panel.

## 12. Web Control Panel

For backups, Mini vMac files, MQTT credentials and system updates, choose **System → Wi-Fi → Web: 5 min** on the device. All clients on your local network have access during that window. Use **Lock Web** to close it. Supply your own emulator files; standard firmware does not download them automatically.

Use a phone or computer connected to the same network as Maclock. Open the
address shown by Maclock in **System > Tools > Diagnostics**.

On a computer, click an icon once to select it and double-click to open it. On
a touchscreen, tap once. Close the window or click outside it to return to the
launcher.

![Macintosh-style web control panel launcher](img/manual/control-panel-launcher.png)

The control panel lets you manage appearance, location, screensavers, timers,
alarms, night mode, chimes, sounds, updates, backups, clock-face and
loading-screen projects, and emulator files.

If you close a window containing unsaved changes, choose whether to continue
editing or discard those changes.

### Add and manage sounds

Open **Sound Manager** to:

- Drag an MP3 into the window or choose one from your device.
- Import an MP3 from a web address.
- Search MyInstants.
- Preview sounds at different volumes.
- Remove sounds you previously added.

Built-in sounds remain available but cannot be removed.

![Sound Manager in the web control panel](img/manual/sound-manager-web.png)

### Create clock faces and loading screens

Open **Clock Face Editor** or **Loading Screen Editor** to manage projects.
Choose a project to preview it, then create, save, rename, duplicate, protect,
or delete it. Protected built-in projects cannot be deleted.

- Import and export projects as JSON or ZIP archives.
- Upload PNG assets to the selected project; project assets stay with that
  project when it is exported.
- Use the Clock Face Editor preview to check a face before selecting it on
  Maclock.
- Use the Loading Screen Editor preview to check its static layers and detected
  I2C module layout. A module that is unavailable is shown in red.

Open **Appearance** to select a loading screen. You can preview the selected
loading screen before saving, and choose its startup sound and volume there.
Maclock uses the selected screen while it starts; if that project is missing or
invalid, it uses a working built-in screen or the legacy startup display.

### Back up your settings

Open **Configuration Backup** to save a copy of your settings. Keep a recent
backup, especially before making many changes. The same application restores a
previous backup.

| Included in ZIP | When selected |
|---|---|
| Settings and alarms + MQTT | Applies preferences and touch calibration |
| Sounds | Replaces matching downloaded sounds |
| Clock faces | Restores face projects and their images |
| Loading screens | Restores loading projects and their images |
| Slideshow photos | Replaces matching photos |
| Floppy disks | Replaces included disks 1–9 |
| ROM | Replaces vMac.ROM if included |

Passwords are excluded. Keep the ZIP private: disks and the ROM may contain personal or licensed material. Only matching paths are replaced. Keep a separate copy of valuable disks and leave room for staging.

Select the ZIP, then uncheck any categories you want to keep unchanged. All seven
are selected initially. Preview additions, replacements and available space
before confirming. Settings include alarms, touch calibration and MQTT preferences,
not passwords. If the broker identity conflicts with a saved password, exclude
settings or clear that password first. Only clear it if you can enter it again.

### Optional home automation

The **MQTT** application connects Maclock to compatible home-automation
systems. Enter the connection details supplied by your home-automation setup.
Maclock then appears as a device that can display notifications.

## 13. Software Updates

Maclock checks for updates when it is online. You can also open
**System > Software Update** or **Software Update** in the web control panel.

| Update settings | Available update |
| --- | --- |
| ![Software Update settings page](img/manual/software-update-page.png) | ![Available update prompt](img/manual/software-update.png) |

- Select **Update** to install the new version.
- Select **Later** to postpone it.
- Select **Ignore** to stop being reminded about that version.

Keep Maclock connected to power and Wi-Fi until the update has finished. A
progress bar shows the installation status. If an update is interrupted,
restart Maclock and let recovery finish. If the download was incomplete, start the update again.

Sounds and emulator files that you added are kept during normal updates. If
Maclock reports that it needs more space, remove unwanted sounds in Sound
Manager and try again.

## 14. Tools and About

Open **System > Tools** to view Diagnostics and maintenance options.
Diagnostics shows whether Maclock's main features are available and provides
useful information when asking for help.

| Tools | Diagnostics | About |
| --- | --- | --- |
| ![System tools](img/manual/tools.png) | ![Maclock diagnostics](img/manual/diagnostics.png) | ![Maclock author and project information](img/manual/about.png) |

The **About** page shows the author and a QR code linking to the Maclock
project.

## 15. Macintosh Emulator

The emulator recreates a classic Macintosh on Maclock. It is available only
when the touchscreen is connected.

| About This Macintosh | MacPaint |
| --- | --- |
| ![About This Macintosh](img/emulator_about.jpg) | ![MacPaint running on Maclock](img/emulator_paint.jpg) |

### Controls

- Drag a finger to move the pointer.
- Touch the top sensor to click.
- Clock acts as Enter.
- Alarm acts as Escape.
- Turn the rotary control to change brightness.

To leave safely, hold **Clock + Alarm** for two seconds. Always leave the
emulator this way before disconnecting power so your Macintosh files are saved
correctly.

### Manage emulator files

Open **Mini vMac Files** in the web control panel to back up, replace, or add
emulator files. Back up anything important before replacing it, then wait for
Maclock to confirm that the new file is installed.

A filesystem upload can replace built-in clock-face and loading-screen assets,
and can also overwrite emulator disks or user-downloaded media. Back up and
restore those files separately when performing filesystem maintenance.

Use only software that you are legally entitled to use.

## 16. Maintenance and Recovery

### Project and asset recovery

If an editor list is empty or a project falls back to the legacy startup
display, confirm that the project and its PNG assets were uploaded to
Maclock's filesystem. Re-uploading the filesystem restores built-in projects,
but does not preserve mutable emulator disks or downloaded media unless they
were backed up first.

### Desktop simulator recovery

Try a separate empty `--state-dir` before using `--reset-state`. Resetting the
profile also deletes its writable disks, settings and calibration. Copy the
whole profile first. Recreating a project directory clears its old deletion
marker so the built-in project is visible again.

## 17. Touchscreen Calibration

Calibrate the touchscreen if taps no longer match the displayed controls.

1. Open Configuration.
2. Press Clock again.
3. Touch and release each crosshair in order.

After the fourth crosshair, Maclock saves the calibration and returns to the
clock. Press Clock during calibration to cancel without saving.

![Touchscreen calibration crosshair](img/manual/touch-calibration.png)
