#pragma once

#include "local_maclock_hal.h"
#include "maclock_app.h"
#include "alarm_ui_internal.h"
#include "../../src/configuration_archive_state.h"
#include <esp_heap_caps.h>
#include <TFT_eSPI.h>
#include <Arduino.h>
#include <cstdlib>
#include <cstdio>
#include <string>

// This covers real worker creation, the upstream ROM wait loop, shutdown
// and playback recovery, not guest execution or hardware timing.
static bool checkEmulatorSessions(MaclockApp &app, LocalMaclockHal &hal)
{
    Preferences prefs;
    if (!prefs.begin("maclock", false) || !prefs.putBool("wifi_on", false)) return false;
    prefs.end();
    app.begin();
    for (auto path : {"/vMac.ROM", "/disk1.dsk"})
    {
        auto file = LittleFS.open(path, "r");
        uint8_t bytes[7];
        if (!file || file.size() != sizeof(bytes) || file.read(bytes, sizeof(bytes)) != sizeof(bytes) ||
            std::memcmp(bytes, "fixture", sizeof(bytes))) return false;
    }
    if (LittleFS.exists("/disk2.dsk")) return false;
    app.requestState(UiState::BootOptions);
    app.tick();
    const auto workers = maclock_local_reap_tasks();
    size_t baseline = 0;
    for (unsigned cycle = 1; cycle <= 50; ++cycle)
    {
        app.requestState(UiState::Emulator);
        app.tick();
        app.tick();
        if (hal.sessionExits() != cycle || app.localState() != UiState::BootOptions ||
            app.localViews().emulator_result != EmulatorResult::Initialization)
        {
            std::fprintf(stderr, "Session %u: exits=%u state=%d result=%d\n", cycle,
                hal.sessionExits(), int(app.localState()), int(app.localViews().emulator_result));
            return false;
        }
        const auto start = millis();
        while (maclock_local_reap_tasks() > workers && millis() - start < 1000) delay(2);
        if (maclock_local_reap_tasks() != workers) return false;
        const auto frames = hal.nonSilentFrames();
        if (!app.audio().play("/quack.mp3", 40)) return false;
        while (hal.nonSilentFrames() == frames && millis() - start < 2500) delay(5);
        if (hal.nonSilentFrames() == frames) return false;
        // The first pass evicts the startup image cache. Compare subsequent
        // sessions at the same point after worker retirement and PCM output.
        const auto blocks = local_heap_live_blocks();
        if (cycle == 1) baseline = blocks;
        if (blocks != baseline)
        {
            std::fprintf(stderr, "Session %u: live heap blocks %zu vs %zu\n", cycle, blocks, baseline);
            return false;
        }
    }
    std::printf("50 short-ROM sessions, %zu persistent workers, audio restored\n", workers);
    return true;
}

// Use the visible controls on the 304x224 display, not private view state.
static bool checkTimerEditor(MaclockApp &app)
{
    const auto hit = [](int x, int y) {
        lv_obj_update_layout(lv_screen_active());
        lv_point_t point{x, y};
        return lv_indev_search_obj(lv_screen_active(), &point);
    };
    const auto press = [&](int x) {
        auto *button = hit(x, 185);
        return button && lv_obj_has_class(button, &lv_button_class) &&
               lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr) == LV_RESULT_OK;
    };
    const auto choose = [&](int x, int y, unsigned index) {
        auto *matrix = hit(x, y);
        if (!matrix || !lv_obj_has_class(matrix, &lv_buttonmatrix_class)) return false;
        lv_buttonmatrix_set_selected_button(matrix, index);
        return lv_obj_send_event(matrix, LV_EVENT_VALUE_CHANGED, nullptr) == LV_RESULT_OK;
    };
    app.timer().start(10);
    app.requestState(UiState::TimerEditor);
    app.tick();
    if (!choose(238, 35, 2) || !choose(184, 140, 2) || !press(152) || !press(55))
        return false;
    app.tick();
    if (!app.timer().active(2) || !*app.timer().label(2) ||
        app.timer().selectedMinutes(2) != 2 || app.localState() != UiState::Normal)
        return false;
    app.requestState(UiState::TimerEditor);
    app.tick();
    return press(55) && !app.timer().active(2) && app.timer().active(0);
}

// Decode into the silent PCM probe. Never open a host playback device or
// save sample data. An acknowledged suspension separates each measurement.
static bool checkAlertAudio(MaclockApp &app, LocalMaclockHal &hal)
{
    hal.freezeRtc(DateTime(2026, 9, 23, 10, 42, 17).unixtime());
    Preferences prefs;
    if (!prefs.begin("maclock", false) || !prefs.putBool("wifi_on", false)) return false;
    prefs.end();
    app.begin();
    app.requestState(UiState::Normal);
    app.tick();
    ControlPanelAlarm alarm;
    alarm.enabled = 1;
    alarm.hour = 10;
    alarm.minute = 42;
    if (!app.applyControlAlarm(0, alarm)) return false;
    app.timer().start(1);
    app.timer().start(1, 2);
    app.timer().update(millis() + 61000);
    app.alarms().poll(DateTime(hal.rtcEpoch()));
    app.tick();
    auto expectAudio = [&](UiState state, uint64_t before) {
        const auto start = millis();
        while (app.localState() == state && hal.nonSilentFrames() == before &&
               millis() - start < 2000)
        {
            app.tick();
            delay(5);
        }
        return app.localState() == state && hal.nonSilentFrames() > before;
    };
    auto interrupt = [&](UiState state) {
        ArchiveUpload<ControlPanelEventSink, archive_detail::RestoreParser> transfer;
        transfer.start(app, archive_detail::Settings, false);
        if (transfer.error.length()) return false;
        const auto before = hal.nonSilentFrames();
        HTTPUpload part{};
        part.status = UPLOAD_FILE_ABORTED;
        transfer.receive(part);
        return transfer.error.length() && expectAudio(state, before);
    };
    if (!expectAudio(UiState::AlarmRinging, 0) || !interrupt(UiState::AlarmRinging))
        return false;
    app.dismissActiveAlarm();
    app.tick();
    if (app.localState() != UiState::TimerFinished || app.timer().finishedIndex() != 0 ||
        !interrupt(UiState::TimerFinished))
        return false;
    const auto before_second = hal.nonSilentFrames();
    app.dismissTimer();
    app.tick();
    if (app.timer().finishedIndex() != 2 || !expectAudio(UiState::TimerFinished, before_second))
        return false;
    app.dismissTimer();
    app.tick();
    return app.localState() == UiState::Normal && checkTimerEditor(app);
}

// No direct event dispatch: drive the encoder, GPIO debounce and loop.
static bool checkRotarySettings(MaclockApp &app)
{
    app.begin();
    app.tick();
    const auto &boot = app.localViews().boot;
    if (app.touchscreenAvailable() || !boot.panel || lv_obj_has_flag(boot.panel, LV_OBJ_FLAG_HIDDEN))
        return false;
    const auto turnAndPress = [&](lv_obj_t *target, int direction, auto changed) {
        for (unsigned step = 0; step < 96 && !lv_obj_has_state(target, LV_STATE_FOCUSED); ++step)
        {
            app.input().setEncoderPosition(app.input().encoderPosition() + direction);
            app.tick();
        }
        if (!lv_obj_has_state(target, LV_STATE_FOCUSED)) return false;
        digitalWrite(GPIO_TOUCH, LOW);
        const auto start = millis();
        while (!changed() && millis() - start < 1500)
        {
            app.tick();
            delay(10);
        }
        digitalWrite(GPIO_TOUCH, HIGH);
        const auto release = millis();
        do {
            app.tick();
            delay(10);
        } while (app.input().discreteTouchPressed() && millis() - release < 1500);
        return !app.input().discreteTouchPressed() && changed();
    };
    const bool before = app.settings().face_customization.continuous_seconds;
    auto *display = lv_obj_get_parent(boot.section_labels[BOOT_OPTIONS_SECTION_DISPLAY]);
    if (!turnAndPress(display, 1, [&] { return boot.page == BOOT_OPTIONS_CLOCK_FACE; }) ||
        !turnAndPress(boot.next, -1, [&] { return boot.page == BOOT_OPTIONS_FACE_SETTINGS; }) ||
        !turnAndPress(boot.continuous_seconds_options, 1, [&] {
            return app.settings().face_customization.continuous_seconds != before;
        }) ||
        !turnAndPress(boot.exit, 1, [&] { return boot.page == BOOT_OPTIONS_HOME; }) ||
        !turnAndPress(boot.exit, -1, [&] { return lv_obj_has_flag(boot.panel, LV_OBJ_FLAG_HIDDEN); }))
    {
        std::fprintf(stderr, "Rotary navigation failed on page %d\n", int(boot.page));
        return false;
    }
    std::printf("Continuous seconds: %d -> %d\n", before,
                app.settings().face_customization.continuous_seconds);
    return true;
}

static bool checkPreviewOwners()
{
    struct Probe : SoundPreviewSink
    {
        unsigned calls = 0;
        uint8_t volume = 0;
        void previewSound(const char *, uint8_t value) override
        {
            ++calls;
            volume = value;
        }
    } alarm, chime;
    SoundSelector first, second;
    auto *parent = lv_obj_create(lv_screen_active());
    first.begin(parent, "/quack.mp3", 40, alarm, nullptr, nullptr);
    second.begin(parent, "/quack.mp3", 80, chime, nullptr, nullptr);
    first.reload("/quack.mp3");
    lv_obj_send_event(first.play_button, LV_EVENT_CLICKED, nullptr);
    lv_obj_send_event(second.play_button, LV_EVENT_CLICKED, nullptr);
    lv_obj_delete(parent);
    return alarm.calls == 1 && alarm.volume == 40 && chime.calls == 1 && chime.volume == 80;
}

static bool checkPanelWindow(LocalMaclockHal &hal, const std::string &out)
{
    TFT_eSPI panel;
    if (panel.getRotation() != 3 || panel.width() != 320 || panel.height() != 240)
        return false;
    panel.fillScreen(TFT_BLACK);
    const uint16_t rgb[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0xffff};
    panel.setAddrWindow(0, 16, 2, 2);
    panel.pushColors(rgb, 1);
    panel.pushColors(rgb + 1, 4, true); // One extra pixel must not spill into row 18.
    const uint16_t wire[] = {0x00f8, 0xe007, 0x1f00};
    panel.setAddrWindow(301, 239, 3, 1);
    panel.pushColors(wire, 3, false);
    panel.setAddrWindow(-1, 20, 2, 1);
    panel.pushColors(rgb, 2);
    panel.setAddrWindow(20, 30, 2, 0);
    panel.pushColors(rgb, 1);
    panel.setAddrWindow(20, 30, 0, 2);
    panel.pushColors(rgb, 1);
    return hal.saveFramebuffer(out + "/tft.ppm", false);
}

// Drive real LVGL views on the app thread, never the interactive SDL window.
// Each fixture run gets a private data tree and an empty preferences directory.
static bool captureVisualFixtures(MaclockApp &app, LocalMaclockHal &hal, const std::string &out,
                                  bool legacy, bool manual)
{
    hal.freezeRtc(DateTime(2026, 9, 23, 10, 42, 17).unixtime());
    Preferences preferences;
    if (!preferences.begin("maclock", false) || !preferences.putBool("wifi_on", false))
        return false;
    preferences.end();
    app.begin();
    const auto save = [&](const std::string &name, bool backlit = false) {
        lv_refr_now(nullptr);
        return hal.saveFramebuffer(out + "/" + name + ".ppm", backlit);
    };
    const auto appearance = [&](const char *face, UiLanguage language) {
        return app.applyControlAppearance(language, 12, app.settings().face_customization,
            app.settings().time_format, face, "macintosh_color");
    };
    if (manual)
    {
        // The RTC is frozen independently of LVGL. Step the animation clock
        // explicitly so disabled buttons never get captured mid-transition.
        struct TickScope
        {
            lv_tick_get_cb_t previous = lv_tick_get_cb();
            ~TickScope() { lv_tick_set_cb(previous); }
        } ticks;
        static uint32_t manual_tick;
        manual_tick = lv_tick_get();
        lv_tick_set_cb([] { return manual_tick; });
        for (int language = 0; language < UI_LANGUAGE_COUNT; ++language)
        {
            if (!appearance("macintosh", static_cast<UiLanguage>(language)))
                return false;
            for (int page = 0; page < BOOT_OPTIONS_PAGE_COUNT; ++page)
            {
                if (!app.showLocalManualPage(page))
                    return false;
                app.tick();
                manual_tick += 1000;
                lv_anim_refr_now();
                if (!save(std::to_string(language) + "-" + std::to_string(page)))
                    return false;
                if (page == BOOT_OPTIONS_PREFERENCES)
                {
                    const auto &boot = app.localViews().boot;
                    if (lv_obj_get_y(boot.brightness_options) - lv_obj_get_y2(boot.brightness_label) < 8)
                    {
                        std::fprintf(stderr, "Brightness label too close to buttons\n");
                        return false;
                    }
                }
                if (page == BOOT_OPTIONS_REGIONAL)
                {
                    const auto &boot = app.localViews().boot;
                    for (auto *button : {boot.regional_hour_button, boot.regional_temperature_button})
                    {
                        if (lv_obj_get_y(button) <= lv_obj_get_y2(boot.date_format_options))
                        {
                            std::fprintf(stderr, "Regional button overlaps date formats\n");
                            return false;
                        }
                    }
                }
                if (page == BOOT_OPTIONS_FACE_SETTINGS)
                {
                    const auto &boot = app.localViews().boot;
                    for (auto *label : {boot.flip_speed_label, boot.colon_blink_label,
                                        boot.continuous_seconds_label, boot.regional_seconds_label})
                    {
                        const auto *button = lv_obj_get_parent(label);
                        if (lv_obj_get_width(label) > lv_obj_get_width(button) - 4 ||
                            lv_obj_get_height(label) > lv_obj_get_height(button) - 4)
                        {
                            std::fprintf(stderr, "Clipped face setting: %s\n", lv_label_get_text(label));
                            return false;
                        }
                    }
                }
            }
        }
        // Exercise the real LVGL registrations, including the independent
        // section index stored on each button, after the reference captures.
        const auto &boot = app.localViews().boot;
        auto click = [](lv_obj_t *button) {
            return button && lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr) == LV_RESULT_OK;
        };
        return click(boot.exit) && boot.page == BOOT_OPTIONS_HOME &&
               click(lv_obj_get_parent(boot.section_labels[BOOT_OPTIONS_SECTION_DISPLAY])) &&
               boot.page == BOOT_OPTIONS_CLOCK_FACE &&
               click(boot.next) && boot.page == BOOT_OPTIONS_FACE_SETTINGS &&
               click(boot.previous) && boot.page == BOOT_OPTIONS_CLOCK_FACE &&
               click(boot.exit) && boot.page == BOOT_OPTIONS_HOME;
    }

    app.requestState(UiState::EmptyScreen);
    app.tick();
    if (!save("boot") || !appearance("macintosh", UI_LANGUAGE_ENGLISH))
        return false;
    app.requestState(UiState::BootPlugins);
    app.tick();
    if (legacy)
        return save("legacy");
    if (!save("loading"))
        return false;

    // Run before the first clock frame, with the real lazy LVGL storage.
    auto &clock = app.localViews().clock;
    ClockRenderSnapshot snapshot{};
    snapshot.current = DateTime(hal.rtcEpoch());
    auto failAllocation = [&](size_t nth) {
        LocalHeapFailure fault(nth, MALLOC_CAP_SPIRAM);
        clock.showCustomFace(snapshot);
        return fault.triggered() && !clock.custom_loaded && clock.custom_error &&
               lv_obj_is_valid(clock.custom_error);
    };
    for (size_t nth = 1; nth <= 3; ++nth)
        if (!failAllocation(nth) || clock.custom_texts || clock.custom_images || clock.custom_visibility)
            return false;
    if (!save("oom-storage") || !clock.showCustomFace(snapshot) || !clock.custom_loaded ||
        !save("oom-reference") || !appearance("departure_board", UI_LANGUAGE_ENGLISH))
        return false;
    // Each random text layer allocates its own variant table. Earlier tables
    // must be releasable when a later allocation fails.
    for (size_t nth = 1; nth <= 10; ++nth)
        if (!failAllocation(nth)) return false;
    if (!save("oom-variant") || !clock.showCustomFace(snapshot) || !clock.custom_loaded ||
        !appearance("macintosh", UI_LANGUAGE_ENGLISH) ||
        !clock.showCustomFace(snapshot) || !clock.custom_loaded || !save("oom-recovered"))
        return false;

    // Discard the synthetic sensor snapshot before the normal clock renders.
    app.clockProjectCommitted("macintosh");
    app.requestState(UiState::Normal);
    app.tick();
    for (const char *face : {"macintosh", "analog", "cassette", "circuit_board",
            "compact_digital", "departure_board", "flip", "lcd", "macos8",
            "newspaper", "odometer", "paint", "windows_xp"})
    {
        if (!appearance(face, UI_LANGUAGE_ENGLISH) || !save(face))
            return false;
    }
    if (!appearance("macintosh", UI_LANGUAGE_ENGLISH) || !save("return") ||
        !appearance("macintosh", UI_LANGUAGE_GERMAN) || !save("german"))
        return false;
    const auto *dateAction = clock.tapActionAt(142, 128);
    if (!dateAction || strcmp(dateAction, "month") || clock.tapActionAt(142, 100))
        return false;

    NightModeSettings night;
    night.enabled = true;
    night.start_hour = 9;
    night.end_hour = 11;
    if (!save("day", true) || !app.applyControlNightMode(night))
        return false;
    app.tick();
    if (!save("night", true))
        return false;
    night.enabled = false;
    if (!app.applyControlNightMode(night))
        return false;
    if (!app.applyControlScreensaver(ScreensaverMode::Studio, 0, true)) return false;
    app.tick();
    if (!clock.studio_root || !save("studio-start")) return false;
    clock.studio_started_ms -= 2600;
    clock.screensaver_last_move_ms = 0;
    clock.updateScreensaver(snapshot);
    if (!save("studio-moved")) return false;
    for (auto mode : {ScreensaverMode::BouncingMac, ScreensaverMode::Starfield})
    {
        if (!app.applyControlScreensaver(mode, 0, true))
            return false;
        app.tick();
        if (!save(mode == ScreensaverMode::BouncingMac ? "bounce" : "stars"))
            return false;
    }
    MqttMessage message;
    message.kind = MqttMessageKind::Notification;
    strlcpy(message.title, "Maclock", sizeof(message.title));
    strlcpy(message.message, "Delivery received", sizeof(message.message));
    app.showMqttMessage(message);
    if (!save("mqtt"))
        return false;
    app.hideMqttMessage();
    if (!save("restored"))
        return false;

    ControlPanelAlarm alarm;
    alarm.enabled = 1;
    alarm.hour = 10;
    alarm.minute = 42;
    if (!app.applyControlAlarm(0, alarm))
        return false;
    app.alarms().poll(DateTime(hal.rtcEpoch()));
    app.tick();
    app.tick(); // The next loop hides the outgoing custom face.
    if (!save("alarm"))
        return false;

    // Suspend an unsaved change with a second alarm. Drive the real callback
    // descriptors, not just the pure navigation decisions.
    auto &model = app.alarms().state();
    const auto click = [](lv_obj_t *button) {
        return button && lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr) == LV_RESULT_OK;
    };
    const auto dismiss = [&] {
        return !lv_obj_has_flag(model.ringing.panel, LV_OBJ_FLAG_HIDDEN) &&
               click(lv_obj_get_parent(model.ringing.dismiss_label));
    };
    if (!dismiss()) return false;
    app.tick();
    if (!app.applyControlAlarm(1, alarm)) return false;
    app.requestState(UiState::AlarmEditor);
    app.tick();
    const auto editMinute = [&] {
        lv_buttonmatrix_set_selected_button(model.editor.time_matrix, 3);
        return lv_obj_send_event(model.editor.time_matrix, LV_EVENT_VALUE_CHANGED, nullptr) == LV_RESULT_OK;
    };
    if (!editMinute() || model.edit_alarms[0].minute != 43) return false;
    app.alarms().poll(DateTime(hal.rtcEpoch()));
    app.tick();
    if (!dismiss()) return false;
    app.tick();
    if (lv_obj_has_flag(model.editor.panel, LV_OBJ_FLAG_HIDDEN) ||
        model.edit_alarms[0].minute != 43 || !click(model.editor.exit)) return false;
    app.tick();
    if (app.alarms().settings(0).minute != 42) return false;
    app.requestState(UiState::AlarmEditor);
    app.tick();
    if (!editMinute() || !click(lv_obj_get_parent(model.editor.home_alarm_label))) return false;
    lv_buttonmatrix_set_selected_button(model.editor.slot_matrix, 7);
    if (lv_obj_send_event(model.editor.slot_matrix, LV_EVENT_VALUE_CHANGED, nullptr) != LV_RESULT_OK ||
        model.selected_alarm != 7 || !editMinute() || !click(lv_obj_get_parent(model.editor.save_label)) ||
        app.alarms().settings(0).minute != 43 || app.alarms().settings(7).minute != 1 ||
        !checkPreviewOwners()) return false;
    auto &desk = app.plus();
    app.requestState(UiState::Normal);
    app.tick();
    desk.clockTap(app.localViews(), 152, 210, millis());
    if (!save("shortcuts") || !click(desk.shortcut(1))) return false;
    app.tick();
    if (app.localState() != UiState::Plus || strcmp(desk.currentKey(), "timer")) return false;
    lv_obj_update_layout(lv_screen_active());
    lv_area_t close;
    lv_obj_get_coords(desk.navButton(4), &close);
    if (lv_area_get_width(&close) != 11 || lv_area_get_height(&close) != 11) return false;
    for (int x : {close.x1 - 4, close.x2 + 4})
    {
        lv_point_t point{x, close.y1 + 5};
        if (lv_indev_search_obj(lv_screen_active(), &point) != desk.navButton(4)) return false;
    }
    const int brightness = app.input().encoderPosition();
    app.input().setEncoderPosition(brightness + 1);
    app.tick();
    if (strcmp(desk.currentKey(), "pomodoro") || app.controlPanelSnapshot().brightness != brightness)
        return false;
    app.input().setEncoderPosition(brightness);
    app.tick();
    if (strcmp(desk.currentKey(), "timer")) return false;
    const unsigned count = desk.pageCount();
    if (count < 8 || count >= 17) return false;
    for (unsigned i = 0; i < count; ++i)
    {
        app.tick();
        if (app.localState() != UiState::Plus || !save(std::string("plus-") + desk.currentKey())) return false;
        if (!strcmp(desk.currentKey(), "diagnostic"))
        {
            for (int color = 0; color < 5; ++color)
            {
                if (!click(desk.navButton(0))) return false;
                app.tick();
                if (!save("rgb-" + std::to_string(color))) return false;
            }
        }
        if (!click(desk.navButton(5))) return false;
    }
    app.tick();
    if (strcmp(desk.currentKey(), "timer") || !save("timer-after-rgb") ||
        !click(desk.navButton(3))) return false;
    app.tick();
    if (!strcmp(desk.currentKey(), "timer") || !click(desk.navButton(4))) return false;
    app.tick();
    if (app.localState() != UiState::Normal) return false;
    // A late release after closing must not reopen an app or act on a hidden control.
    if (!click(desk.shortcut(1))) return false;
    app.tick();
    if (app.localState() != UiState::Normal) return false;
    const auto tap = [&](lv_point_t point) {
        lv_obj_update_layout(lv_screen_active());
        return click(lv_indev_search_obj(lv_screen_active(), &point));
    };
    for (lv_point_t outside : {lv_point_t{2, 100}, lv_point_t{301, 100},
                               lv_point_t{150, 8}, lv_point_t{150, 222}})
    {
        desk.clockTap(app.localViews(), 285, 210, millis());
        if (!click(desk.shortcut(1))) return false;
        app.tick();
        if (!tap({43, 64})) return false;
        app.tick();
        if (app.localState() != UiState::Plus || !tap(outside)) return false;
        app.tick();
        if (app.localState() != UiState::Normal)
        {
            std::fprintf(stderr, "Outside click at %d,%d did not close the app\n", outside.x, outside.y);
            return false;
        }
    }
    app.requestState(UiState::BootOptions);
    app.tick();
    return checkPanelWindow(hal, out);
}
