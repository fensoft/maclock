#include "saver_scene_json.h"
#include "project_file.h"
#include "control_panel.h"

#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <NetworkClient.h>
#include <WebServer.h>
#include <lvgl.h>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
#include <WiFiClient.h>
#include <esp_heap_caps.h>
#include <miniz.h>
#else
#include <zlib.h>
#endif

#include "audio_volume.h"
#include "brightness.h"
#include "configuration_archive.h"
#include "control_panel_page.h"
#include "control_panel_sound_library.h"

LV_FONT_DECLARE(lv_font_chicago_8);
LV_FONT_DECLARE(lv_font_chicago_24);
LV_FONT_DECLARE(lv_font_chicago_32);
LV_FONT_DECLARE(lv_font_chicago_48);
LV_FONT_DECLARE(lv_font_chicago_digits_6);
LV_FONT_DECLARE(lv_font_chicago_digits_10);
LV_FONT_DECLARE(lv_font_chicago_digits_40);
LV_FONT_DECLARE(lv_font_chicago_digits_56);
LV_FONT_DECLARE(lv_font_seven_segment_24);
LV_FONT_DECLARE(lv_font_seven_segment_48);
LV_FONT_DECLARE(lv_font_seven_segment_64);
LV_FONT_DECLARE(lv_font_seven_segment_80);
LV_FONT_DECLARE(lv_font_seven_segment_96);

#include "control_panel_internal.h"

namespace
{

static bool read_uint(ControlPanelService &panel,
    const char *name, uint32_t minimum, uint32_t maximum,
    uint32_t &value)
{
    if (!panel.state().server.hasArg(name))
        return false;

    const String text = panel.state().server.arg(name);
    if (!text.length())
        return false;
    for (const char character : text)
    {
        if (character < '0' || character > '9')
            return false;
    }

    const unsigned long parsed = strtoul(text.c_str(), nullptr, 10);
    if (parsed < minimum || parsed > maximum)
        return false;
    value = static_cast<uint32_t>(parsed);
    return true;
}

static bool read_optional_uint(ControlPanelService &panel,
    const char *name, uint32_t minimum, uint32_t maximum,
    uint32_t &value)
{
    return !panel.state().server.hasArg(name) ||
           read_uint(panel, name, minimum, maximum, value);
}

static bool read_sound_arg(ControlPanelService &panel, const char *name, String &sound)
{
    if (!panel.state().server.hasArg(name))
        return false;
    sound = panel.state().server.arg(name);
    for (size_t i = 0; i < SoundSelector::count(); ++i)
    {
        const char *path = SoundSelector::pathAt(i);
        if (path && sound.equalsIgnoreCase(path))
        {
            sound = path;
            return true;
        }
    }
    return false;
}

static bool read_sound(ControlPanelService &panel, String &sound)
{
    return read_sound_arg(panel, "sound", sound);
}
static void append_mqtt_json(
    JsonObject mqtt, const MqttSnapshot &snapshot, bool compact = false)
{
    if (!compact)
    {
        mqtt["enabled"] = snapshot.settings.enabled;
        mqtt["host"] = snapshot.settings.host;
        mqtt["port"] = snapshot.settings.port;
        mqtt["username"] = snapshot.settings.username;
        mqtt["passwordSet"] = snapshot.password_set;
    }
    mqtt["connected"] = snapshot.connected;
    mqtt["status"] = snapshot.status;
    mqtt["deviceId"] = snapshot.device_id;
    mqtt["topicBase"] = snapshot.topic_base;
    mqtt["displayState"] = snapshot.display_state;
    mqtt["currentId"] = snapshot.current_id;
    mqtt["pendingId"] = snapshot.pending_id;
    mqtt["lastId"] = snapshot.last_id;
    mqtt["lastResult"] = snapshot.last_result;
    mqtt["droppedInbound"] = snapshot.dropped_inbound;
    mqtt["lastError"] = snapshot.last_error;
    if (compact) return;
    mqtt["sound"] = snapshot.sound;
    mqtt["soundVolume"] = snapshot.sound_volume;
    mqtt["backlight"] = snapshot.backlight;
    mqtt["doNotDisturb"] = snapshot.do_not_disturb;
    mqtt["timerActive"] = snapshot.timer_active;
    mqtt["screensaver"] = snapshot.screensaver;
    mqtt["wifiRssi"] = snapshot.wifi_rssi;
    mqtt["firmwareVersion"] = snapshot.firmware_version;
    mqtt["temperatureValid"] = snapshot.temperature_valid;
    mqtt["temperature"] = snapshot.temperature;
}

static void append_timers(JsonDocument &document, const ControlPanelSnapshot &snapshot, bool compact)
{
    JsonArray timers = document["timers"].to<JsonArray>();
    for (const auto &slot : snapshot.timers)
    {
        JsonObject timer = timers.add<JsonObject>();
        timer["active"] = slot.active;
        timer["paused"] = slot.paused;
        timer["remaining"] = slot.remaining_seconds;
        if (!compact)
        {
            timer["minutes"] = slot.minutes;
            timer["label"] = slot.label;
            timer["sound"] = slot.sound;
            timer["volume"] = slot.volume;
        }
    }
    document["timer"].set(timers[0]); // legacy clients control slot one
}

static void send_state(ControlPanelService &panel)
{
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service is unavailable", 503);
        return;
    }

    const ControlPanelSnapshot snapshot =
        panel.state().events->controlPanelSnapshot();
    JsonDocument document;
    document["maintenanceAllowed"] = panel.maintenanceAllowed();

    JsonObject appearance =
        document["appearance"].to<JsonObject>();
    document["touchscreenPresent"] =
        snapshot.touchscreen_present;
    appearance["language"] =
        static_cast<uint8_t>(snapshot.settings.language);
    appearance["customClockFace"] = snapshot.settings.custom_clock_face;
    appearance["loadingScreen"] = snapshot.settings.loading_screen;
    appearance["animationSpeed"] = static_cast<uint8_t>(
        snapshot.settings.face_customization.flip_speed);
    appearance["colonBlink"] = static_cast<uint8_t>(
        snapshot.settings.face_customization.colon_blink);
    appearance["continuousSeconds"] =
        snapshot.settings.face_customization.continuous_seconds;
    appearance["brightness"] = snapshot.brightness;
    appearance["hourFormat"] =
        static_cast<uint8_t>(
            snapshot.settings.time_format.hour_format);
    appearance["showSeconds"] =
        snapshot.settings.time_format.show_seconds;

    JsonObject screensaver =
        document["screensaver"].to<JsonObject>();
    screensaver["mode"] =
        static_cast<uint8_t>(
            snapshot.settings.screensaver_mode);
    screensaver["delay"] =
        snapshot.settings.screensaver_delay_index;
    saver_scene::write(screensaver["scene"].to<JsonObject>(), snapshot.settings.saver_scene);
    screensaver["active"] =
        snapshot.screensaver_active;

    JsonObject system_sounds =
        document["systemSounds"].to<JsonObject>();
    system_sounds["startup"] = snapshot.startup_sound;
    system_sounds["startupVolume"] =
        snapshot.startup_volume;
    system_sounds["floppy"] = snapshot.floppy_sound;
    system_sounds["floppyVolume"] =
        snapshot.floppy_volume;

    JsonObject night = document["night"].to<JsonObject>();
    night["enabled"] = snapshot.settings.night_mode.enabled;
    night["start"] = snapshot.settings.night_mode.start_hour;
    night["end"] = snapshot.settings.night_mode.end_hour;
    night["screenOff"] =
        snapshot.settings.night_mode.screen_off_enabled;
    night["offHour"] =
        snapshot.settings.night_mode.screen_off_hour;

    JsonObject chime = document["chime"].to<JsonObject>();
    chime["mode"] =
        static_cast<uint8_t>(snapshot.settings.chime.mode);
    chime["sound"] = snapshot.chime_sound;
    chime["volume"] = snapshot.settings.chime.volume;
    chime["quiet"] = snapshot.settings.chime.quiet_enabled;
    chime["quietStart"] =
        snapshot.settings.chime.quiet_start_hour;
    chime["quietEnd"] =
        snapshot.settings.chime.quiet_end_hour;

    JsonArray alarms = document["alarms"].to<JsonArray>();
    for (const ControlPanelAlarm &alarm : snapshot.alarms)
    {
        JsonObject item = alarms.add<JsonObject>();
        item["enabled"] = alarm.enabled != 0;
        item["hour"] = alarm.hour;
        item["minute"] = alarm.minute;
        item["weekdays"] = alarm.weekdays;
        item["sound"] = alarm.sound;
        item["volume"] = alarm.volume;
        item["oneTime"] = alarm.one_time;
        item["gradualVolume"] = alarm.gradual_volume;
        item["sunrise"] = alarm.sunrise;
        item["label"] = alarm.label;
    }
    JsonObject upcoming =
        document["upcomingAlarm"].to<JsonObject>();
    upcoming["valid"] = snapshot.upcoming_alarm.valid;
    upcoming["snoozed"] =
        snapshot.upcoming_alarm.snoozed;
    upcoming["oneTime"] =
        snapshot.upcoming_alarm.one_time;
    upcoming["index"] = snapshot.upcoming_alarm.index;
    upcoming["dayOffset"] =
        snapshot.upcoming_alarm.day_offset;
    upcoming["weekday"] =
        snapshot.upcoming_alarm.weekday;
    upcoming["hour"] = snapshot.upcoming_alarm.hour;
    upcoming["minute"] = snapshot.upcoming_alarm.minute;
    upcoming["label"] = snapshot.upcoming_alarm.label;

    append_timers(document, snapshot, false);

    JsonObject location =
        document["location"].to<JsonObject>();
    location["city"] = snapshot.location.city;
    location["country"] = snapshot.location.country;
    location["resolved"] = snapshot.location.resolved;
    location["timezone"] = snapshot.location.timezone;

    JsonArray sounds = document["sounds"].to<JsonArray>();
    panel.state().sound_library.appendSnapshot(sounds, snapshot);
    const size_t filesystem_total = LittleFS.totalBytes();
    const size_t filesystem_used = LittleFS.usedBytes();
    JsonObject storage =
        document["storage"].to<JsonObject>();
    storage["total"] = filesystem_total;
    storage["used"] = filesystem_used;
    storage["free"] =
        filesystem_total > filesystem_used
            ? filesystem_total - filesystem_used
            : 0;
    append_update_json(
        document["update"].to<JsonObject>(), snapshot.update);
    append_mqtt_json(
        document["mqtt"].to<JsonObject>(), snapshot.mqtt);

    send_json(panel, document);
}

static void send_status(ControlPanelService &panel)
{
    if (!panel.state().events)
    {
        send_result(panel, false, "Control service is unavailable", 503);
        return;
    }

    const ControlPanelSnapshot snapshot =
        panel.state().events->controlPanelSnapshot();
    JsonDocument document;
    document["maintenanceAllowed"] = panel.maintenanceAllowed();
    append_timers(document, snapshot, true);
    document["screensaver"]["active"] =
        snapshot.screensaver_active;
    JsonObject upcoming =
        document["upcomingAlarm"].to<JsonObject>();
    upcoming["valid"] = snapshot.upcoming_alarm.valid;
    upcoming["snoozed"] =
        snapshot.upcoming_alarm.snoozed;
    upcoming["oneTime"] =
        snapshot.upcoming_alarm.one_time;
    upcoming["index"] = snapshot.upcoming_alarm.index;
    upcoming["dayOffset"] =
        snapshot.upcoming_alarm.day_offset;
    upcoming["weekday"] =
        snapshot.upcoming_alarm.weekday;
    upcoming["hour"] = snapshot.upcoming_alarm.hour;
    upcoming["minute"] = snapshot.upcoming_alarm.minute;
    upcoming["label"] = snapshot.upcoming_alarm.label;
    append_update_json(
        document["update"].to<JsonObject>(), snapshot.update, true);
    append_mqtt_json(
        document["mqtt"].to<JsonObject>(), snapshot.mqtt, true);
    send_json(panel, document);
}
static void catalog_projects(JsonArray items, bool loading)
{
    const String root = loading ? "/loading" : "/clockface";
    File directory = LittleFS.open(root.c_str());
    if (!directory || !directory.isDirectory()) return;
    JsonDocument filter;
    filter["name"] = true;
    for (File entry = directory.openNextFile(); entry; entry = directory.openNextFile())
    {
        if (!entry.isDirectory()) continue;
        const String path = entry.name();
        const String id = path.substring(path.lastIndexOf("/") + 1);
        if (!id.length() || (loading ? safe_loading_name(id) : safe_clockface_name(id)) != id) continue;
        File project = LittleFS.open((root + "/" + id +
            (loading ? "/loading.json" : "/clockface.json")).c_str(), "r");
        if (!project || project.isDirectory()) continue;
        JsonDocument metadata;
        const bool valid = !deserializeJson(metadata, project, DeserializationOption::Filter(filter));
        const char *name = valid ? metadata["name"].as<const char *>() : nullptr;
        JsonObject option = items.add<JsonObject>();
        option["id"] = id;
        option["name"] = name && *name ? String(name) : id;
    }
}

static void send_appearance_catalog(ControlPanelService &panel)
{
    JsonDocument document;
    catalog_projects(document["faces"].to<JsonArray>(), false);
    catalog_projects(document["screens"].to<JsonArray>(), true);
    if (document.overflowed()) return send_result(panel, false, "Catalog too large", 503);
    send_json(panel, document);
}

static void apply_appearance(ControlPanelService &panel)
{
    uint32_t language = 0;
    uint32_t brightness = 0;
    uint32_t hour_format = 0;
    uint32_t show_seconds = 0;
    FaceCustomizationSettings face_customization;
    String custom_clock_face;
    String loading_screen;
    uint32_t flip_speed =
        static_cast<uint8_t>(face_customization.flip_speed);
    uint32_t colon_blink =
        static_cast<uint8_t>(face_customization.colon_blink);
    uint32_t continuous_seconds =
        face_customization.continuous_seconds ? 1 : 0;
    if (!read_uint(panel,
            "language", 0, UI_LANGUAGE_COUNT - 1, language) ||
        !read_uint(panel, "brightness", 0, kBrightnessMax, brightness) ||
         !read_uint(panel,
             "hourFormat", 0,
             static_cast<uint8_t>(HourFormat::Count) - 1,
             hour_format) ||
         !read_uint(panel, "showSeconds", 0, 1, show_seconds) ||
        !read_uint(panel,
            "animationSpeed", 0,
             static_cast<uint8_t>(
                 FlipAnimationSpeed::Count) -
                 1,
            flip_speed) ||
         !read_uint(panel, "colonBlink", 0,
             static_cast<uint8_t>(ColonBlinkInterval::Count) - 1,
             colon_blink) ||
         !read_uint(panel, "continuousSeconds", 0, 1, continuous_seconds))
    {
        send_result(panel, false, "Invalid appearance settings", 400);
        return;
    }
    if (panel.state().server.hasArg("customClockFace"))
        custom_clock_face = safe_clockface_name(panel.state().server.arg("customClockFace"));
    if (panel.state().server.hasArg("customClockFace") &&
        panel.state().server.arg("customClockFace").length() && !custom_clock_face.length())
    {
        send_result(panel, false, "Invalid custom clock face", 400);
        return;
    }
    if (panel.state().server.hasArg("loadingScreen"))
        loading_screen = safe_loading_name(panel.state().server.arg("loadingScreen"));
    if (panel.state().server.hasArg("loadingScreen") &&
        panel.state().server.arg("loadingScreen").length() && !loading_screen.length())
    {
        send_result(panel, false, "Invalid loading screen", 400);
        return;
    }
    const auto requested_language = static_cast<UiLanguage>(language);
    if (custom_clock_face.length() && !ProjectContract::validFile(
            String("/clockface/") + custom_clock_face + "/clockface.json", false, requested_language))
    {
        send_result(panel, false, "Invalid clock face project", 400);
        return;
    }
    if (loading_screen.length() && !ProjectContract::validFile(
            String("/loading/") + loading_screen + "/loading.json", true, requested_language))
    {
        send_result(panel, false, "Loading screen not found", 404);
        return;
    }

    TimeFormatSettings time_format;
    time_format.hour_format =
        static_cast<HourFormat>(hour_format);
    time_format.show_seconds = show_seconds != 0;
    face_customization.flip_speed =
        static_cast<FlipAnimationSpeed>(flip_speed);
    face_customization.colon_blink =
        static_cast<ColonBlinkInterval>(colon_blink);
    face_customization.continuous_seconds = continuous_seconds != 0;
    const bool applied = panel.state().events &&
        panel.state().events->applyControlAppearance(
            requested_language,
            static_cast<uint8_t>(brightness),
            face_customization,
            time_format,
            custom_clock_face.c_str(),
            loading_screen.c_str());
    send_result(panel,
        applied,
        applied ? "Appearance updated" : "Appearance was not updated",
        applied ? 200 : 500);
}

static void apply_screensaver(ControlPanelService &panel)
{
    uint32_t mode = 0;
    uint32_t delay = 0;
    const String action = panel.state().server.arg("action");
    const bool launch_now = action == "launch";
    SaverScene scene;
    const bool has_scene = panel.state().server.hasArg("scene");
    if (has_scene && !saver_scene::parse(panel.state().server.arg("scene").c_str(), scene))
    {
        send_result(panel, false, "Invalid saver scene", 400);
        return;
    }
    if ((!launch_now && action != "save") ||
        !read_uint(panel,
            "mode", 0,
            static_cast<uint8_t>(
                ScreensaverMode::Count) -
                1,
            mode) ||
        !read_uint(panel,
            "delay", 0,
            kScreensaverDelayCount - 1,
            delay))
    {
        send_result(panel,
            false, "Invalid screensaver settings", 400);
        return;
    }

    const bool applied = panel.state().events &&
        panel.state().events->applyControlScreensaver(
            static_cast<ScreensaverMode>(mode),
            static_cast<uint8_t>(delay),
            launch_now, has_scene ? &scene : nullptr);
    send_result(panel,
        applied,
        applied
            ? (launch_now
                   ? "Screensaver launched"
                   : "Screensaver settings saved")
            : "Screensaver settings were not applied",
        applied ? 200 : 500);
}

#ifdef MACLOCK_LOCAL
static void show_local_manual_page(ControlPanelService &panel)
{
    uint32_t page = 0;
    if (!read_uint(panel, "page", 0, 20, page) || !panel.state().events ||
        !panel.state().events->showLocalManualPage(static_cast<uint8_t>(page)))
    {
        send_result(panel, false, "Invalid manual page", 400);
        return;
    }
    send_result(panel, true, "Manual page displayed", 200);
}
#endif

static void apply_location(ControlPanelService &panel)
{
    String city = panel.state().server.arg("city");
    String country = panel.state().server.arg("country");
    city.trim();
    country.trim();
    country.toUpperCase();
    const bool country_valid =
        !country.length() ||
        (country.length() == 2 &&
         country[0] >= 'A' && country[0] <= 'Z' &&
         country[1] >= 'A' && country[1] <= 'Z');
    if (!city.length() || city.length() > 48 ||
        !country_valid)
    {
        send_result(panel, false, "Invalid location settings", 400);
        return;
    }

    const bool applied = panel.state().events &&
        panel.state().events->applyControlLocation(
            city.c_str(), country.c_str());
    send_result(panel,
        applied,
        applied ? "Location update started"
                : "Location was not updated",
        applied ? 200 : 500);
}

static void apply_mqtt(ControlPanelService &panel)
{
    uint32_t enabled = 0;
    uint32_t port = 0;
    uint32_t clear_password = 0;
    String host = panel.state().server.arg("host");
    String username = panel.state().server.arg("username");
    String password = panel.state().server.arg("password");
    host.trim();
    username.trim();

    if (!read_uint(panel, "enabled", 0, 1, enabled) ||
        !read_uint(panel, "port", 1, 65535, port) ||
        !read_uint(panel, "clearPassword", 0, 1, clear_password) ||
        host.length() > kMqttHostMaxLength ||
        username.length() > kMqttUsernameMaxLength ||
        password.length() > kMqttPasswordMaxLength ||
        (enabled != 0 && !host.length()))
    {
        send_result(panel, false, "Invalid MQTT settings", 400);
        return;
    }

    MqttSettings settings;
    settings.enabled = enabled != 0;
    settings.port = static_cast<uint16_t>(port);
    strlcpy(settings.host, host.c_str(), sizeof(settings.host));
    strlcpy(
        settings.username, username.c_str(),
        sizeof(settings.username));
    const char *new_password =
        password.length() ? password.c_str() : nullptr;
    const bool applied = panel.state().events &&
        panel.state().events->applyControlMqtt(
            settings, new_password, clear_password != 0);
    send_result(panel,
        applied,
        applied ? "MQTT settings saved"
                : "MQTT settings were not saved",
        applied ? 200 : 500);
}

static void apply_alarm(ControlPanelService &panel)
{
    uint32_t index = 0;
    uint32_t enabled = 0;
    uint32_t hour = 0;
    uint32_t minute = 0;
    uint32_t weekdays = 0;
    uint32_t volume = 0;
    uint32_t one_time = 0;
    uint32_t gradual_volume = 0;
    uint32_t sunrise = 0;
    String sound;
    String label = panel.state().server.arg("label");
    label.trim();
    if (!read_uint(panel,
            "index", 0, kControlPanelAlarmCount - 1, index) ||
        !read_uint(panel, "enabled", 0, 1, enabled) ||
        !read_uint(panel, "hour", 0, 23, hour) ||
        !read_uint(panel, "minute", 0, 59, minute) ||
        !read_uint(panel, "weekdays", 0, 0x7F, weekdays) ||
        !read_uint(panel,
            "volume", 0, kAudioVolumeLevelCount - 1, volume) ||
        !read_uint(panel, "oneTime", 0, 1, one_time) ||
        !read_uint(panel,
            "gradualVolume", 0, 1, gradual_volume) ||
        !read_uint(panel, "sunrise", 0, 1, sunrise) ||
        label.length() > kAlarmLabelMaxLength ||
        !read_sound(panel, sound))
    {
        send_result(panel, false, "Invalid alarm settings", 400);
        return;
    }

    ControlPanelAlarm alarm;
    alarm.enabled = static_cast<uint8_t>(enabled);
    alarm.hour = static_cast<uint8_t>(hour);
    alarm.minute = static_cast<uint8_t>(minute);
    alarm.weekdays = static_cast<uint8_t>(weekdays);
    alarm.volume = static_cast<uint8_t>(volume);
    alarm.one_time = one_time != 0;
    alarm.gradual_volume = gradual_volume != 0;
    alarm.sunrise = sunrise != 0;
    strlcpy(
        alarm.label, label.c_str(), sizeof(alarm.label));
    strlcpy(alarm.sound, sound.c_str(), sizeof(alarm.sound));
    const bool applied = panel.state().events &&
        panel.state().events->applyControlAlarm(index, alarm);
    send_result(panel,
        applied,
        applied ? "Alarm saved" : "Alarm was not saved",
        applied ? 200 : 500);
}

static void apply_timer(ControlPanelService &panel)
{
    uint32_t index = 0;
    const bool set_label = panel.state().server.hasArg("label");
    String label = panel.state().server.arg("label");
    label.trim();
    uint32_t minutes = 0;
    uint32_t volume = 0;
    String sound;
    const String action = panel.state().server.arg("action");
    const bool start = action == "start";
    const bool cancel = action == "cancel";
    if ((!start && !cancel && action != "save") ||
        !read_optional_uint(panel, "index", 0, kTimerCount - 1, index) ||
        label.length() > kTimerLabelMaxLength ||
        !read_uint(panel, "minutes", 1, 1440, minutes) ||
        !read_uint(panel,
            "volume", 0, kAudioVolumeLevelCount - 1, volume) ||
        !read_sound(panel, sound))
    {
        send_result(panel, false, "Invalid timer settings", 400);
        return;
    }

    ControlPanelTimer timer;
    strlcpy(timer.label, label.c_str(), sizeof(timer.label));
    timer.minutes = static_cast<uint16_t>(minutes);
    timer.volume = static_cast<uint8_t>(volume);
    strlcpy(timer.sound, sound.c_str(), sizeof(timer.sound));
    const bool applied = panel.state().events &&
        panel.state().events->applyControlTimer(index, timer, start, cancel, set_label);
    send_result(panel,
        applied,
        cancel ? "Timer cancelled"
               : (start ? "Timer started" : "Timer defaults saved"),
        applied ? 200 : 500);
}

static void apply_night(ControlPanelService &panel)
{
    uint32_t enabled = 0;
    uint32_t start = 0;
    uint32_t end = 0;
    uint32_t screen_off = 0;
    uint32_t off_hour = 0;
    if (!read_uint(panel, "enabled", 0, 1, enabled) ||
        !read_uint(panel, "start", 0, 23, start) ||
        !read_uint(panel, "end", 0, 23, end) ||
        !read_uint(panel, "screenOff", 0, 1, screen_off) ||
        !read_uint(panel, "offHour", 0, 23, off_hour))
    {
        send_result(panel, false, "Invalid night-mode settings", 400);
        return;
    }

    NightModeSettings settings;
    settings.enabled = enabled != 0;
    settings.start_hour = static_cast<uint8_t>(start);
    settings.end_hour = static_cast<uint8_t>(end);
    settings.screen_off_enabled = screen_off != 0;
    settings.screen_off_hour = static_cast<uint8_t>(off_hour);
    const bool applied = panel.state().events &&
        panel.state().events->applyControlNightMode(settings);
    send_result(panel,
        applied,
        applied ? "Night mode saved" : "Night mode was not saved",
        applied ? 200 : 500);
}

static void apply_chime(ControlPanelService &panel)
{
    uint32_t mode = 0;
    uint32_t volume = 0;
    uint32_t quiet = 0;
    uint32_t quiet_start = 0;
    uint32_t quiet_end = 0;
    String sound;
    if (!read_uint(panel,
            "mode", 0,
            static_cast<uint8_t>(ChimeMode::Count) - 1, mode) ||
        !read_uint(panel,
            "volume", 0, kAudioVolumeLevelCount - 1, volume) ||
        !read_uint(panel, "quiet", 0, 1, quiet) ||
        !read_uint(panel, "quietStart", 0, 23, quiet_start) ||
        !read_uint(panel, "quietEnd", 0, 23, quiet_end) ||
        !read_sound(panel, sound))
    {
        send_result(panel, false, "Invalid chime settings", 400);
        return;
    }

    ChimeSettings settings;
    settings.mode = static_cast<ChimeMode>(mode);
    settings.volume = static_cast<uint8_t>(volume);
    settings.quiet_enabled = quiet != 0;
    settings.quiet_start_hour =
        static_cast<uint8_t>(quiet_start);
    settings.quiet_end_hour =
        static_cast<uint8_t>(quiet_end);
    const bool applied = panel.state().events &&
        panel.state().events->applyControlChime(settings, sound.c_str());
    send_result(panel,
        applied,
        applied ? "Chime settings saved"
                : "Chime settings were not saved",
        applied ? 200 : 500);
}

static void preview_sound(ControlPanelService &panel)
{
    uint32_t volume = 0;
    String sound;
    if (!read_uint(panel, "volume", 10, 100, volume) ||
        !audio_volume_is_level(static_cast<uint8_t>(volume)) ||
        !read_sound(panel, sound))
    {
        send_result(panel, false, "Invalid sound preview", 400);
        return;
    }

    const bool started = panel.state().events &&
        panel.state().events->previewControlSound(
            sound.c_str(), static_cast<uint8_t>(volume));
    send_result(panel,
        started,
        started ? "Playing sound" : "Sound could not be played",
        started ? 200 : 500);
}

static void preview_loading_screen(ControlPanelService &panel)
{
    const String screen = safe_loading_name(panel.state().server.arg("screen"));
    if (!screen.length() || !ProjectContract::validFile(
            String("/loading/") + screen + "/loading.json", true, localization_get_language()))
    {
        send_result(panel, false, "Loading screen not found", 404);
        return;
    }
    const bool started = panel.state().events &&
        panel.state().events->previewControlLoadingScreen(screen.c_str());
    send_result(panel, started,
        started ? "Loading screen preview started" :
            "Loading screen preview is unavailable",
        started ? 200 : 409);
}

static void apply_system_sounds(ControlPanelService &panel)
{
    uint32_t startup_volume = 0;
    uint32_t floppy_volume = 0;
    String startup;
    String floppy;
    if (!read_sound_arg(panel, "startup", startup) ||
        !read_uint(panel,
            "startupVolume", 10, 100, startup_volume) ||
        !read_sound_arg(panel, "floppy", floppy) ||
        !read_uint(panel,
            "floppyVolume", 10, 100, floppy_volume) ||
        !audio_volume_is_level(
            static_cast<uint8_t>(startup_volume)) ||
        !audio_volume_is_level(
            static_cast<uint8_t>(floppy_volume)))
    {
        send_result(panel, false, "Invalid system sound settings", 400);
        return;
    }

    const bool applied = panel.state().events &&
        panel.state().events->applyControlSystemSounds(
            startup.c_str(),
            static_cast<uint8_t>(startup_volume),
            floppy.c_str(),
            static_cast<uint8_t>(floppy_volume));
    send_result(panel,
        applied,
        applied ? "System sounds saved"
                : "System sounds were not saved",
        applied ? 200 : 500);
}

void register_control_panel_settings_routes_impl(ControlPanelService &panel)
{
    auto &server = panel.state().server;
    server.on("/api/state", HTTP_GET, panel_handler<send_state>(panel));
    server.on("/api/appearance/catalog", HTTP_GET, panel_handler<send_appearance_catalog>(panel));
    server.on("/api/status", HTTP_GET, panel_handler<send_status>(panel));
    server.on("/api/appearance", HTTP_POST, panel_handler<apply_appearance>(panel));
    server.on("/api/loading/preview", HTTP_POST, panel_handler<preview_loading_screen>(panel));
#ifdef MACLOCK_LOCAL
    server.on("/api/manual/page", HTTP_POST, panel_handler<show_local_manual_page>(panel));
#endif
    server.on("/api/location", HTTP_POST, panel_handler<apply_location>(panel));
    maintenance_route(panel, "/api/mqtt", HTTP_POST, panel_handler<apply_mqtt>(panel));
    server.on("/api/screensaver", HTTP_POST, panel_handler<apply_screensaver>(panel));
    server.on("/api/alarm", HTTP_POST, panel_handler<apply_alarm>(panel));
    server.on("/api/timer", HTTP_POST, panel_handler<apply_timer>(panel));
    server.on("/api/night", HTTP_POST, panel_handler<apply_night>(panel));
    server.on("/api/chime", HTTP_POST, panel_handler<apply_chime>(panel));
    server.on("/api/sounds", HTTP_POST, panel_handler<apply_system_sounds>(panel));
    server.on("/api/preview", HTTP_POST, panel_handler<preview_sound>(panel));
}
} // namespace

void register_control_panel_settings_routes(ControlPanelService &panel)
{
    register_control_panel_settings_routes_impl(panel);
}
