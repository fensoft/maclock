#pragma once
#include <ArduinoJson.h>
#include <Preferences.h>
#include "floppy_edge.h"
#include "plus_network.h"
#include "focus_cycle.h"
#include "calendar_grid.h"
#include "weather_history.h"
#include "pocket_arcade.h"
#include "pixel_pet.h"
#include "live_stream.h"
#include <lvgl.h>
struct UiContext;

class MaclockApp;

// All public entry points run on the application loop, including HTTP routes.
class Companion
{
public:
    explicit Companion(MaclockApp &owner) : app(owner) {}
    void begin();
    void tick(uint32_t now, bool floppy, bool available);
    bool networkBusy() const { return network.busy(); }

private:
    MaclockApp &app;
    Preferences store;
    bool writable = false;
    FloppyEdge sensor;
    PlusNetwork network;
    JsonDocument rules;

    JsonDocument rotation;
    String activeFace;
    uint32_t checkedFace = 0;
    void rotate(uint32_t now);
public:
    const char *face() const { return activeFace.c_str(); }
private:
    FocusCycle focus;
    unsigned inboxIndex = 0;
    uint32_t displayedMessage = 0;
    lv_obj_t *networkText = nullptr;
    unsigned tileIndex = 0;
    DashboardTile shownTile;
    uint32_t sentAt = 0;
    bool sent = false;
    unsigned agendaIndex = 0;
    unsigned newsIndex = 0;
    bool secondFeed = false;
    enum Page { News, Agenda, Dashboard, Inbox,
        Focus, World, Countdown, Arcade, Pet, Terminal, Pranks, Jukebox, Checkup, Month, History, Outlook, Timers, Pages };
    JsonDocument navigation;
    uint32_t navigationRevision = 0;
    static Page pageAt(unsigned index);
    const char *pageKey(Page id) const;
    bool available(const char *key) const;
    bool available(Page id) const;
    unsigned sequence(Page *out, bool all) const;
    unsigned tileCount() const;
    const DashboardTile *tileAt(unsigned index) const;
    size_t trackCount() const;
    const char *trackAt(size_t index) const;
    WeatherHistory history;
    bool shortChart = false, showGauge = false;
    lv_obj_t *chart = nullptr;
    int measurement(WeatherHistory::Point point) const;
    static void drawHistory(lv_event_t *event);
    void showHistory();
    CalendarGrid month;
    lv_obj_t *calendar = nullptr;
    int currentDay = 0, selectedDay = 0;
    bool followToday = true;
    static void calendarEvent(lv_event_t *event);
    void showCalendar();
    Page page = Pages;
    bool allApps = true;
    size_t timerIndex = 0;
    lv_obj_t *desktop = nullptr, *menuTime = nullptr, *counter = nullptr;
    lv_obj_t *overlay = nullptr;
    uint32_t overlayStarted = 0;
    void buildScreen(UiContext &ctx);
    void switchPage(Page next);
    void navigate(int direction);
    void openSequence(bool all, bool last);
    void openAction(const char *action);
    void showTimers(uint32_t now);
    bool redraw = true;
    uint32_t painted = 0;
    lv_obj_t *panel = nullptr, *title = nullptr, *value = nullptr, *detail = nullptr;
    lv_obj_t *buttons[6] = {};
public:
    void clockTap(UiContext &ctx, int x, int y, uint32_t now);
    void dismissShortcuts();
    void updateShortcuts(uint32_t now);
    bool rotaryEnabled() const { return navigation["rotary"] | true; }
    void turn(int delta);
    void show(UiContext &ctx, uint32_t now, bool entering);
    void press(unsigned key);
    void hide(bool suspended);
    void stopLive() { live.stop(); }
#ifdef MACLOCK_LOCAL
    unsigned pageCount() const { Page ids[Pages]; return sequence(ids, allApps); }
    const char *currentKey() const { return pageKey(page); }
    lv_obj_t *shortcut(unsigned key) { return lv_obj_get_child(overlay, key); }
    lv_obj_t *navButton(unsigned key) { return buttons[key]; }
#endif
private:
    size_t cityIndex = 0;
    JsonDocument world;
    static uint32_t deadline(const char *text);
    JsonDocument countdown;

    JsonDocument theme;
    PocketArcade arcade;
    PixelPet pet;
    lv_obj_t *petSprite = nullptr;
    static void drawPet(lv_event_t *event);
    unsigned terminalPage = 0;
    unsigned joke = 0;
    bool playing = false;
    size_t track = 0;
    uint32_t playback = 0;
    void playTrack();
    void stopPlaylist();
    JsonDocument jukebox;
    unsigned testPage = 0;
    uint8_t testColor = 0;
    char addresses[64] = {};
    LiveStream live;
    bool configure(const String &key, JsonDocument &data, bool write);
    bool save(const char *key, const JsonDocument &data);
    void action(const char *name);
};
