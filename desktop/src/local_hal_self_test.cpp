#include "local_hal_self_test.h"

#include <Arduino.h>
#include <Adafruit_BMP5xx.h>
#include <EEPROM.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <RTClib.h>
#include <TFT_eSPI.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_heap_caps.h>

#include "maclock_hal.h"
#include "host_compat.h"
#include "local_maclock_hal.h"
#include "alarm_ui.h"
#include "timer_ui.h"
#include "settings_store.h"
#include "wifi_mode.h"

#include <httplib.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <thread>
#include <vector>

namespace
{
constexpr uint8_t kBytes[] = {0x4D, 0x41, 0x43, 0x4B};

bool require(bool condition, const char *message)
{
    if (!condition)
        std::cerr << "Local HAL self-test: " << message << "\n";
    return condition;
}

bool i2cPresent(uint8_t address)
{
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

bool testDevices()
{
    if (!require(Wire.begin(I2C_SDA, I2C_SCL), "Wire.begin failed") ||
        !require(i2cPresent(0x18), "ES8311 is missing") ||
        !require(i2cPresent(0x38), "FT6336 is missing") ||
        !require(i2cPresent(0x47), "BMP5xx is missing") ||
        !require(i2cPresent(0x68), "RTC is missing") ||
        !require(!i2cPresent(0x50), "unexpected BMP at 0x50"))
    {
        return false;
    }

    RTC_DS3231 rtc;
    if (!require(rtc.begin(&Wire), "DS3231 did not initialize"))
        return false;
    const DateTime before = rtc.now();
    rtc.adjust(DateTime(before.unixtime() + 60));
    const DateTime adjusted = rtc.now();
    if (!require(
            adjusted.unixtime() >= before.unixtime() + 59,
            "RTC session offset did not apply"))
    {
        return false;
    }
    local_maclock_hal().resetRtc();

    Adafruit_BMP5xx bmp;
    return require(
               bmp.begin(0x47, &Wire) && bmp.performReading(),
               "BMP5xx reading failed") &&
           require(
               std::fabs(bmp.temperature - 21.0f) < 0.1f,
               "BMP5xx temperature mismatch");
}

bool testAlarmDelivery(Preferences &preferences)
{
    AlarmService alarms;
    alarms.begin(preferences);
    AlarmSettings once;
    once.enabled = 1;
    once.one_time = 1;
    once.hour = 0;
    const DateTime midnight(2026, 12, 28); // Monday
    if (!require(alarms.configure(0, once, "/quack.mp3") &&
                     alarms.configure(1, once, "/quack.mp3"),
                 "cannot configure simultaneous alarms"))
        return false;
    alarms.poll(midnight);
    if (!require(alarms.takeDue() == 0 &&
                     !alarms.settings(0).enabled && alarms.settings(1).enabled,
                 "first delivery consumed a second one-time alarm"))
        return false;

    const uint32_t start = UINT32_MAX - 1000;
    alarms.snooze(0, start);
    alarms.poll(DateTime(midnight.unixtime() + 3600), start + 30000);
    alarms.poll(DateTime(midnight.unixtime() - 3600), start + 60000);
    const DateTime later(midnight.unixtime() + 61);
    alarms.poll(later, start + 61000);
    if (!require(alarms.takeDue() == 1 && !alarms.settings(1).enabled &&
                     alarms.takeDue() == -1,
                 "queued alarm lost across minute boundary or repeated"))
        return false;

    alarms.snooze(1, start + 61000);
    AlarmSettings weekly;
    weekly.enabled = 1;
    weekly.weekdays = 1;
    weekly.hour = 0;
    weekly.minute = 9;
    const DateTime nine(midnight.unixtime() + 540);
    UpcomingAlarm next;
    if (!require(alarms.configure(2, weekly, "/quack.mp3") &&
                     alarms.upcoming(later, next, start + 61000) && next.snoozed &&
                     next.index == 0,
                 "a second snooze replaced the first"))
        return false;
    alarms.poll(nine, start + 540000);
    alarms.poll(nine, start + 540000);
    if (!require(alarms.takeDue() == 0 && alarms.takeDue() == 2 &&
                     alarms.takeDue() == -1,
                 "weekly alarm lost or duplicated alongside snooze"))
        return false;
    weekly.volume = 0;
    alarms.configure(2, weekly, "/quack.mp3");
    alarms.poll(nine, start + 540000);
    if (!require(alarms.takeDue() == -1, "editing repeated a fired alarm"))
        return false;
    alarms.poll(DateTime(nine.unixtime() + 61), start + 601000);
    if (!require(alarms.takeDue() == 1, "second snooze lost"))
        return false;
    alarms.poll(DateTime(2026, 12, 29, 0, 9));
    if (!require(alarms.takeDue() == -1, "weekly alarm fired on Tuesday"))
        return false;
    alarms.poll(DateTime(2027, 1, 4, 0, 9));
    alarms.poll(DateTime(2027, 1, 4, 0, 10, 1));
    if (!require(alarms.takeDue() == 2 && alarms.takeDue() == -1,
                 "alarm lost during a settings visit"))
        return false;

    alarms.configure(0, once, "/quack.mp3");
    alarms.configure(1, once, "/quack.mp3");
    const DateTime next_midnight(2027, 1, 5);
    alarms.poll(next_midnight);
    if (!require(alarms.takeDue() == 0, "missing first alarm before restart"))
        return false;
    alarms.begin(preferences);
    alarms.poll(next_midnight);
    if (!require(alarms.takeDue() == 1 && alarms.takeDue() == -1,
                 "restart lost unpresented alarm or repeated delivered one"))
        return false;

    // The RTC exposes local civil time. Spring skips 02:30; autumn repeats
    // it. The next-alarm display must make the same decision as delivery.
    weekly.weekdays = 1U << 6; // Sunday
    weekly.hour = 2;
    weekly.minute = 30;
    if (!require(alarms.configure(2, weekly, "/quack.mp3"), "cannot configure DST alarm"))
        return false;
    alarms.poll(DateTime(2027, 3, 28, 1, 59));
    alarms.poll(DateTime(2027, 3, 28, 3, 0));
    if (!require(alarms.takeDue() == -1, "spring jump replayed a skipped alarm"))
        return false;
    const DateTime first(2027, 10, 31, 2, 30);
    alarms.poll(first);
    if (!require(alarms.takeDue() == 2, "first autumn occurrence missing"))
        return false;
    const DateTime repeated(2027, 10, 31, 2, 0);
    alarms.poll(repeated);
    if (!require(alarms.upcoming(repeated, next) && next.index == 2 &&
                     next.unix_time == DateTime(2027, 11, 7, 2, 30).unixtime(),
                 "upcoming preview advertised an already delivered autumn occurrence"))
        return false;
    alarms.poll(first);
    if (!require(alarms.takeDue() == -1, "fall-back correction repeated an alarm"))
        return false;
    alarms.poll(DateTime(2027, 11, 7, 2, 30));
    return require(alarms.takeDue() == 2 && alarms.takeDue() == -1,
                   "autumn suppression blocked the next weekly occurrence");
}

bool testAlarmMigration(Preferences &preferences)
{
    AlarmService alarms;
    // Historical records include padding to a 4-byte boundary.
    uint8_t legacy[24] = {0x4D, 0x52, 0x4C, 0x41, 1};
    legacy[17] = 1;
    legacy[18] = 13;
    legacy[20] = 0x7F;
    legacy[22] = 2;
    for (uint8_t version : {1, 2})
    {
        legacy[4] = version;
        preferences.putBytes("alarms_v1", legacy, sizeof(legacy));
        alarms.begin(preferences);
        uint8_t original[sizeof(legacy)]{};
        if (!require(preferences.getBytesLength("alarms_v1") == sizeof(legacy) &&
                     preferences.getBytes("alarms_v1", original, sizeof(original)) == sizeof(original) &&
                     !memcmp(legacy, original, sizeof(original)), "boot rewrote legacy alarms before OTA confirmation"))
            return false;
        alarms.begin(preferences);
        if (!require(alarms.settings(2).enabled && alarms.settings(2).hour == 13 &&
                     alarms.volume(2) == (version == 1 ? 80 : 40) && !alarms.settings(7).enabled,
                     "migration lost the legacy alarm or its volume"))
            return false;
    }

    uint8_t v3[108] = {0x4D, 0x52, 0x4C, 0x41, 3};
    v3[73] = 1;
    v3[74] = 6;
    v3[76] = 0x7F;
    v3[79] = 1;
    strcpy(reinterpret_cast<char *>(v3 + 82), "Morning");
    preferences.putBytes("alarms_v1", v3, sizeof(v3));
    preferences.putString("alarm_sound_2", "/startup.mp3");
    alarms.begin(preferences);
    uint8_t original[sizeof(v3)]{};
    if (!require(preferences.getBytesLength("alarms_v1") == sizeof(v3) &&
                 preferences.getBytes("alarms_v1", original, sizeof(original)) == sizeof(original) &&
                 !memcmp(v3, original, sizeof(original)), "boot rewrote v3 alarms before OTA confirmation"))
        return false;
    const auto once = alarms.settings(2);
    if (!require(once.enabled && once.one_time && !strcmp(once.label, "Morning") &&
                 !strcmp(alarms.soundPreference(2), "/startup.mp3") &&
                 alarms.configure(7, once, "/floppy.mp3"), "v3 migration or eighth alarm failed"))
        return false;
    alarms.begin(preferences);
    const DateTime six(2027, 1, 1, 6, 0);
    alarms.poll(six, 100);
    if (!require(alarms.takeDue() == 2 && alarms.takeDue() == 7 &&
                 alarms.takeDue() == -1 && !strcmp(alarms.soundPreference(7), "/floppy.mp3"),
                 "simultaneous migrated alarms were lost or reordered"))
        return false;
    alarms.snooze(7, 100);
    alarms.poll(DateTime(six.unixtime() + 540), 540100);
    return require(alarms.takeDue() == 7 && alarms.takeDue() == -1,
                   "snoozed eighth alarm was lost");
}

bool testTimerQueue(Preferences &preferences)
{
    TimerService timers;
    preferences.putUShort("timer_minutes", 13);
    timers.begin(preferences);
    if (!require(timers.selectedMinutes() == 13 && timers.selectedMinutes(2) == 25,
                 "old timer preference applied to the wrong slot"))
        return false;
    const uint32_t tick = UINT32_MAX - 1000;
    timers.start(1, 0, tick);
    timers.togglePause(0, tick + 501);
    timers.update(tick + 90000);
    if (!require(timers.paused(0) && timers.remainingSeconds(tick + 90000) == 60 &&
                 !timers.soonestRemaining(tick + 90000) && !timers.takeFinished(),
                 "pause lost the remaining duration")) return false;
    timers.togglePause(0, tick + 90000);
    timers.update(tick + 149498);
    if (!require(!timers.takeFinished(), "resumed timer expired early")) return false;
    timers.update(tick + 149499);
    if (!require(timers.takeFinished(), "resumed timer lost its deadline")) return false;
    timers.start(2, 0, tick);
    timers.start(1, 1, tick);
    timers.start(1, 2, tick);
    if (!require(timers.remainingSeconds(tick + 1000) == 119 &&
                 timers.soonestRemaining(tick + 1000) == 59, "wrong clock countdown"))
        return false;
    timers.update(tick + 120000);
    if (!require(timers.takeFinished() && timers.finishedIndex() == 1 &&
                 timers.takeFinished() && timers.finishedIndex() == 2 &&
                 timers.takeFinished() && timers.finishedIndex() == 0 &&
                 !timers.takeFinished(), "timer queue lost deadline or slot order across wrap"))
        return false;
    timers.start(1, 0, tick);
    if (!timers.configure(1, "/quack.mp3", 1, 2, "Tea")) return false;
    timers.start(1, 2, tick);
    timers.update(tick + 60000);
    if (!require(timers.takeFinished() && timers.finishedIndex() == 0,
                 "missing first simultaneous timer")) return false;
    if (!timers.configure(5, "/startup.mp3", 4, 2, "Rice")) return false;
    timers.start(5, 2, tick + 60001);
    if (!require(timers.takeFinished() && timers.finishedIndex() == 2 &&
                 timers.finishedVolume() == 20 && timers.active(2) &&
                 !timers.takeFinished(), "restart discarded or modified a queued timer")) return false;
    timers.cancel(2);
    timers.start(1, 0, tick);
    timers.start(1, 2, tick);
    timers.cancel();
    timers.update(tick + 60000);
    return require(timers.takeFinished() && timers.finishedIndex() == 2 &&
                   !timers.takeFinished(), "cancel stopped the wrong countdown");
}

bool testSecondsPersistence(bool write)
{
    SettingsStore store;
    if (!require(store.begin(), "cannot open clock settings"))
        return false;
    FaceCustomizationSettings face;
    TimeFormatSettings format;
    face.continuous_seconds = write;
    format.show_seconds = !write;
    if (!write)
    {
        const AppSettings rebooted = store.load();
        if (!require(rebooted.face_customization.continuous_seconds &&
                         !rebooted.time_format.show_seconds,
                     "seconds settings did not survive reboot independently"))
            return false;
    }
    if (!require(store.saveFaceCustomization(face) && store.saveTimeFormat(format),
                 "saving seconds settings failed"))
        return false;
    const AppSettings saved = store.load();
    store.preferences().end();
    store.preferences().begin("maclock", true);
    if (!require(store.saveFaceCustomization(face) && store.saveTimeFormat(format),
                 "identical settings triggered a read-only write"))
        return false;
    face.continuous_seconds = !face.continuous_seconds;
    format.show_seconds = !format.show_seconds;
    return require(!store.saveFaceCustomization(face) && !store.saveTimeFormat(format) &&
                       !store.saveBrightness(4) && !store.saveCustomClockFace("alternate"),
                   "read-only store acknowledged a durable save") &&
           require(saved.face_customization.continuous_seconds == write &&
                       saved.time_format.show_seconds == !write,
                   "continuous and visible seconds disagree with saved values");
}

bool testWifiIsolation()
{
    // Do not start a network task. The settings and locks must belong
    // to the service that received the command, not the last one created.
    static Preferences first_store, second_store;
    static WifiService first, second;
    if (!first_store.begin("wifi-a", false) || !second_store.begin("wifi-b", false))
        return false;
    first.begin(first_store);
    second.begin(second_store);
    first.setEnabled(false);
    second.setEnabled(true);
    return require(first.setLocation("Nantes", "fr") && second.setLocation("Rome", "it") &&
                   !first.snapshot().enabled && second.snapshot().enabled &&
                   first_store.getString("wifi_city", "") == "Nantes" &&
                   second_store.getString("wifi_city", "") == "Rome" &&
                   !strcmp(first.backupSettings().country, "FR") &&
                   !strcmp(second.backupSettings().country, "IT"),
                   "Wi-Fi settings leaked across service instances");
}

bool writePersistence()
{
    if (!testWifiIsolation()) return false;
    Preferences preferences;
    if (!require(
            preferences.begin("hal-test", false),
            "Preferences begin failed"))
    {
        return false;
    }
    if (!require(preferences.putBool("123456789012345", true) == 1 &&
                     preferences.putBool("1234567890123456", true) == 0 &&
                     !preferences.isKey("1234567890123456"),
                 "Preferences did not enforce 15-byte NVS keys") ||
        !testSecondsPersistence(true))
        return false;
    const bool preferences_ok =
        preferences.putBool("bool", true) == sizeof(bool) &&
        preferences.putUChar("uchar", 42) == sizeof(uint8_t) &&
        preferences.putUShort("ushort", 4242) ==
            sizeof(uint16_t) &&
        preferences.putInt("int", -123456) == sizeof(int32_t) &&
        preferences.putDouble("double", 12.5) ==
            sizeof(double) &&
        preferences.putString("string", "Maclock") == 7 &&
        preferences.putBytes(
            "bytes", kBytes, sizeof(kBytes)) ==
            sizeof(kBytes);
    preferences.end();
    if (!require(preferences_ok, "Preferences write failed"))
        return false;

    if (!require(EEPROM.begin(64), "EEPROM begin failed"))
        return false;
    EEPROM.write(7, 0xA5);
    if (!require(EEPROM.commit(), "EEPROM commit failed"))
        return false;

    if (!require(LittleFS.begin(), "LittleFS mount failed") ||
        !preferences.begin("hal-test", false) ||
        !testAlarmDelivery(preferences) ||
        !testAlarmMigration(preferences) ||
        !testTimerQueue(preferences) ||
        !require(
            LittleFS.exists("/startup.mp3"),
            "LittleFS base layer is unavailable") ||
        !require(
            static_cast<bool>(LittleFS.open("/")),
            "LittleFS root is unavailable") ||
        !require(
            !LittleFS.exists("/../startup.mp3") &&
                !LittleFS.open("/../../escape.bin", "w") &&
                !LittleFS.open("//server/share", "w") &&
                !LittleFS.open("C:/escape.bin", "w") &&
                !LittleFS.open("/bad\\name", "w") &&
                !LittleFS.open("/stream:name", "w") &&
                !LittleFS.open("/trailing.", "w"),
            "LittleFS accepted an unsafe virtual path")
#ifdef _WIN32
        || !require(
            !LittleFS.open("/NUL", "w") &&
                !LittleFS.exists("/STARTUP.MP3") &&
                !LittleFS.open("/STARTUP.MP3", "w"),
            "LittleFS accepted a Windows name or case alias")
#endif
    )
    {
        return false;
    }
    fs::File file =
        LittleFS.open("/__local_hal_smoke.bin", "w");
    if (!require(
            file &&
                file.write(kBytes, sizeof(kBytes)) ==
                    sizeof(kBytes),
            "LittleFS overlay write failed"))
    {
        return false;
    }
    file.close();
    // The host may resolve differently cased names to the same file.
    // LittleFS must never open, erase or replace that alias.
    const auto source_root = maclock_host_path(maclock_hal().storage().dataDirectory());
    const auto overlay_root = maclock_host_path(maclock_hal().storage().stateDirectory()) / "littlefs";
    if (std::filesystem::exists(source_root / "STARTUP.MP3") &&
        !require(!LittleFS.exists("/STARTUP.MP3") && !LittleFS.open("/STARTUP.MP3", "w") &&
                 !LittleFS.mkdir("/LOADING/alias") &&
                 !LittleFS.rename("/__local_hal_smoke.bin", "/STARTUP.MP3"),
                 "source case alias accepted"))
        return false;
    if (std::filesystem::exists(overlay_root / "__LOCAL_HAL_SMOKE.BIN") &&
        !require(!LittleFS.exists("/__LOCAL_HAL_SMOKE.BIN") &&
                 !LittleFS.open("/__LOCAL_HAL_SMOKE.BIN", "w") &&
                 !LittleFS.remove("/__LOCAL_HAL_SMOKE.BIN") &&
                 !LittleFS.rename("/__LOCAL_HAL_SMOKE.BIN", "/wrong.bin"),
                 "overlay case alias accepted"))
        return false;
    if (!require(LittleFS.mkdir("/overlay-test") &&
                 LittleFS.rename("/__local_hal_smoke.bin", "/overlay-test/keep.bin") &&
                 !LittleFS.rename("/overlay-test", "/overlay-test/child") &&
                 LittleFS.rename("/overlay-test", "/overlay-moved") &&
                 !LittleFS.exists("/overlay-test/keep.bin") &&
                 LittleFS.exists("/overlay-moved/keep.bin"),
                 "overlay-only directory rename failed"))
        return false;
    if (!require(LittleFS.rename("/boot.png", "/renamed.png") &&
                     !LittleFS.exists("/boot.png") && LittleFS.exists("/renamed.png") &&
                     !LittleFS.rename("/missing", "/boot.png") && !LittleFS.exists("/boot.png"),
                 "source-only rename or failed rename damaged a marker"))
        return false;
    if (!require(LittleFS.mkdir("/loading/macintosh") &&
                     LittleFS.remove("/loading/macintosh/boot.png") &&
                     LittleFS.exists("/loading/macintosh/loading.json") &&
                     LittleFS.rename("/loading/macintosh", "/loading/revision") &&
                     LittleFS.exists("/loading/revision/loading.json") &&
                     !LittleFS.exists("/loading/revision/boot.png") &&
                     !LittleFS.exists("/loading/macintosh/loading.json"),
                 "mixed overlay directory rename failed"))
        return false;
    const auto source_path =
        std::filesystem::path(
            maclock_hal().storage().dataDirectory()) /
        "__local_hal_smoke.bin";
    const auto startup_source =
        std::filesystem::path(
            maclock_hal().storage().dataDirectory()) /
        "startup.mp3";
    return require(
               !std::filesystem::exists(source_path),
               "LittleFS write modified the repository base") &&
           require(
               LittleFS.remove("/startup.mp3") &&
                   !LittleFS.exists("/startup.mp3") &&
                   std::filesystem::exists(startup_source),
               "LittleFS overlay deletion failed");
}

bool verifyPersistence()
{
    if (!testSecondsPersistence(false))
        return false;
    Preferences preferences;
    uint8_t bytes[sizeof(kBytes)]{};
    if (!require(
            preferences.begin("hal-test", true),
            "Preferences reopen failed"))
    {
        return false;
    }
    const bool preferences_ok =
        preferences.getBool("bool", false) &&
        preferences.getUChar("uchar", 0) == 42 &&
        preferences.getUShort("ushort", 0) == 4242 &&
        preferences.getInt("int", 0) == -123456 &&
        std::fabs(
            preferences.getDouble("double", 0) - 12.5) <
            0.001 &&
        std::strcmp(
            preferences.getString("string", "").c_str(),
            "Maclock") == 0 &&
        preferences.getBytes(
            "bytes", bytes, sizeof(bytes)) == sizeof(bytes) &&
        std::memcmp(bytes, kBytes, sizeof(bytes)) == 0;
    preferences.end();
    if (!require(preferences_ok, "Preferences verify failed"))
        return false;

    if (!require(
            EEPROM.begin(64) && EEPROM.read(7) == 0xA5,
            "EEPROM persistence failed"))
    {
        return false;
    }
    if (!require(LittleFS.begin() && !LittleFS.exists("/boot.png") &&
                     LittleFS.exists("/renamed.png") &&
                     LittleFS.exists("/loading/revision/loading.json") &&
                     !LittleFS.exists("/loading/macintosh/loading.json") &&
                     LittleFS.mkdir("/loading/macintosh") &&
                     LittleFS.exists("/loading/macintosh/loading.json") &&
                     !LittleFS.exists("/loading/macintosh/boot.png"),
                 "LittleFS remount or directory recreation failed"))
        return false;
    if (!require(
            !LittleFS.exists("/startup.mp3"),
            "LittleFS overlay deletion did not persist"))
    {
        return false;
    }
    if (!require(!LittleFS.exists("/overlay-test/keep.bin") && !LittleFS.exists("/wrong.bin"),
                 "failed move leaked across restart"))
        return false;
    fs::File file =
        LittleFS.open("/overlay-moved/keep.bin", "r");
    uint8_t overlay_bytes[sizeof(kBytes)]{};
    return require(
        file &&
            file.read(overlay_bytes, sizeof(overlay_bytes)) ==
                sizeof(overlay_bytes) &&
            std::memcmp(
                overlay_bytes, kBytes,
                sizeof(overlay_bytes)) == 0,
        "LittleFS overlay persistence failed");
}

bool testDisplayAndAudio()
{
    {
        LocalHeapFailure failSecond(2, MALLOC_CAP_INTERNAL);
        void *other = heap_caps_malloc(4, MALLOC_CAP_SPIRAM);
        void *first = heap_caps_malloc(4, MALLOC_CAP_INTERNAL);
        void *failed = heap_caps_aligned_alloc(64, 64, MALLOC_CAP_INTERNAL);
        void *retry = heap_caps_calloc(2, 4, MALLOC_CAP_INTERNAL);
        const bool ok = other && first && !failed && failSecond.triggered() && retry;
        for (void *block : {other, first, failed, retry}) heap_caps_free(block);
        if (!require(ok, "capability-filtered one-shot heap failure")) return false;
    }
    void *aligned = heap_caps_aligned_alloc(
        64, 257, MALLOC_CAP_DEFAULT);
    if (!require(
            aligned &&
                reinterpret_cast<uintptr_t>(aligned) % 64 == 0,
            "aligned heap allocation failed"))
        return false;
    heap_caps_free(aligned);

    TFT_eSPI display;
    display.init();
    display.fillScreen(TFT_BLACK);
    const uint16_t pixels[] = {
        TFT_WHITE, TFT_RED, TFT_RED, TFT_WHITE};
    display.startWrite();
    display.setAddrWindow(10, 10, 2, 2);
    display.pushColors(pixels, 4);
    display.endWrite();

    constexpr size_t kSilentFrames = 44100 / 4;
    std::vector<int16_t> silence(kSilentFrames * 2);
    auto &audio = maclock_hal().audio();
    audio.setVolume(100);
    audio.setMuted(false);
    const auto audio_started =
        std::chrono::steady_clock::now();
    const bool written =
        audio.write(
            silence.data(),
            kSilentFrames, 2) ==
        kSilentFrames;
    audio.drain();
    const auto audio_elapsed =
        std::chrono::duration_cast<
            std::chrono::milliseconds>(
            std::chrono::steady_clock::now() -
            audio_started)
            .count();
    audio.setMuted(true);
    return require(
        written &&
            audio_elapsed >= 50 &&
            audio_elapsed < 1000,
        "I2S/audio real-time drain failed");
}

bool testNetworkFaults()
{
    httplib::Server fixture;
    fixture.set_read_timeout(1);
    fixture.Get("/cut", [](const auto &, auto &response) {
        response.set_header("ETag", "incomplete");
        response.set_content_provider(128, "text/plain",
            [](size_t offset, size_t, httplib::DataSink &sink) {
                return !offset && sink.write("partial", 7);
            });
    });
    fixture.Get("/slow", [](const auto &, auto &response) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        response.set_content("late", "text/plain");
    });
    fixture.Get("/ready", [](const auto &, auto &response) {
        response.set_header("ETag", "complete");
        response.set_content("ready", "text/plain");
    });
    const auto port = fixture.bind_to_any_port("127.0.0.1");
    if (port <= 0) return false;
    std::thread listener([&] { fixture.listen_after_bind(); });
    fixture.wait_until_ready();
    const String origin = String("127.0.0.1:") + String(port);
    NetworkClient client;
    HTTPClient http;
    auto request = [&](const char *scheme, const char *path, int timeout) {
        http.setTimeout(timeout);
        return http.begin(client, String(scheme) + origin + path) ? http.GET() : 0;
    };
    const bool cut = request("http://", "/cut", 2000) < 0 &&
                     !http.getString().length() && !http.header("etag").length();
    const bool timeout = request("http://", "/slow", 80) < 0 && !http.getString().length();
    // A plaintext peer must never be accepted as a TLS endpoint.
    const bool tls = request("https://", "/ready", 2000) < 0 && !http.getString().length();
    const bool retry = request("http://", "/ready", 2000) == 200 &&
                       http.getString() == "ready" && http.header("ETag") == "complete";
    fixture.stop();
    listener.join();
    return require(cut, "failed transfer exposed partial bytes or headers") &&
           require(timeout, "late response accepted") && require(tls, "TLS protocol error ignored") &&
           require(retry, "HTTP client did not recover");
}

bool testNetworkServer()
{
    if (!require(
            WiFi.scanNetworks() == 1 &&
                WiFi.SSID(0) == "Mac Host Network",
            "simulated Wi-Fi scan failed"))
    {
        return false;
    }
    WiFi.begin("Mac Host Network", "anything");
    if (!require(
            WiFi.status() == WL_CONNECTED &&
                WiFi.localIP().toString() == "127.0.0.1",
            "simulated Wi-Fi connection failed"))
    {
        return false;
    }

    WebServer server(80);
    static constexpr char compressed_body[] = {
        static_cast<char>(0x1f), static_cast<char>(0x8b),
        static_cast<char>(0x08), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x03),
        static_cast<char>(0x03), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00),
        static_cast<char>(0x00), static_cast<char>(0x00)};
    server.on(
        "/hal-self-test", HTTP_GET,
        [&server]()
        {
            server.send(200, "text/plain", "Maclock");
        });
    server.on(
        "/hal-client-error", HTTP_GET,
        [&server]()
        {
            server.send(409, "text/plain", "Protected");
        });
    server.on(
        "/hal-precompressed", HTTP_GET,
        [&server]()
        {
            server.sendHeader("Content-Encoding", "gzip");
            server.send_P(
                200, "text/html", compressed_body,
                sizeof(compressed_body));
        });
    server.begin();

    std::atomic<bool> finished{false};
    std::atomic<bool> response_ok{false};
    const uint16_t port =
        maclock_hal().network().remapServerPort(80);
    std::thread client(
        [&]()
        {
            httplib::Client http("127.0.0.1", port);
            http.set_connection_timeout(2);
            const auto response = http.Get("/hal-self-test");
            const auto client_error =
                http.Get("/hal-client-error");
            httplib::Client raw_http("127.0.0.1", port);
            raw_http.set_connection_timeout(2);
            raw_http.set_decompress(false);
            httplib::Headers gzip_headers = {
                {"Accept-Encoding", "gzip"}};
            const auto precompressed = raw_http.Get(
                "/hal-precompressed", gzip_headers);
            response_ok =
                response && response->status == 200 &&
                response->body == "Maclock" &&
                client_error && client_error->status == 409 &&
                client_error->body == "Protected" &&
                precompressed && precompressed->status == 200 &&
                !precompressed->has_header("Content-Encoding") &&
                precompressed->body.empty();
            finished = true;
        });
    const uint32_t started = millis();
    while (!finished && millis() - started < 3000)
    {
        server.handleClient();
        delay(1);
    }
    server.stop();
    client.join();
    return require(
        finished && response_ok,
        "localhost firmware server dispatch failed");
}
} // namespace

bool maclock_local_run_self_test(
    LocalHalSelfTestMode mode)
{
    const bool common =
        testDevices() &&
        testDisplayAndAudio() &&
        testNetworkServer() &&
        testNetworkFaults();
    const bool persistence =
        mode == LocalHalSelfTestMode::Write
            ? writePersistence()
            : verifyPersistence();
    const bool passed = common && persistence;
    std::cout << "Local HAL self-test ("
              << (mode == LocalHalSelfTestMode::Write
                      ? "write"
                      : "verify")
              << ") " << (passed ? "passed" : "failed")
              << "\n";
    return passed;
}
