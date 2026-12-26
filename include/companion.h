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
        Focus, World, Countdown, Arcade, Pet, Terminal, Pranks, Jukebox, Checkup, Month, History, Outlook, Pages };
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
    Page page = Focus;
    static constexpr unsigned iconCount = 8;
    enum DeskKey : unsigned { Clock = iconCount, Paper, Trash, Edit, Previous, Next, Settings, Close, KeyCount };
    lv_obj_t *desktop = nullptr, *dock = nullptr, *counter = nullptr;
    lv_obj_t *keys[KeyCount] = {};
    uint32_t removed = 0;
    uint8_t paper = 0, sheet = 0;
    bool browsingTrash = false, removing = false, opened = false;
    bool dragging = false;
    lv_point_t dragStart{};
    void buildDesktop();
    void refreshDesktop();
    void desktopCommand(unsigned key);
    void showWindow(bool visible);
    static void desktopEvent(lv_event_t *event);
    static void drawPaper(lv_event_t *event);
    static void drawIcon(lv_event_t *event);
    const char *pageName(Page id) const;
    unsigned iconAt(unsigned slot) const;
    unsigned sheets() const;
    bool redraw = true;
    uint32_t painted = 0;
    lv_obj_t *panel = nullptr, *title = nullptr, *value = nullptr, *detail = nullptr;
    lv_obj_t *buttons[6] = {};
public:
    void show(UiContext &ctx, uint32_t now, bool entering);
    void press(unsigned key);
    void hide(bool suspended);
    void stopLive() { live.stop(); }
#ifdef MACLOCK_LOCAL
    size_t pageCount() const { return Pages; }
    lv_obj_t *desktopButton(unsigned key) { return key < KeyCount ? keys[key] : nullptr; }
    bool windowOpen() const { return opened; }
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
