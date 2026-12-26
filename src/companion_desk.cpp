#include "ui/view_actions.h"
#include "maclock_version.h"
#include "pressure_outlook.h"
#include <algorithm>
#include "mqtt_history.h"

namespace
{
struct Swatch { unsigned color; const char *code; bool dark; };
constexpr Swatch swatches[] = {
    {0xff0000, "R", false}, {0x00ff00, "G", false}, {0x0000ff, "B", true},
    {0xffffff, "W", false}, {0, "K", true}
};
constexpr unsigned swatchCount = sizeof(swatches) / sizeof(swatches[0]);

const char *deskText(const char *en, const char *fr, const char *es, const char *de, const char *it)
{
    const char *labels[] = {en, fr, es, de, it};
    return labels[localization_get_language()];
}

}

void Companion::drawPet(lv_event_t *event)
{
    auto &pet = static_cast<Companion *>(lv_event_get_user_data(event))->pet;
    auto *layer = lv_event_get_layer(event);
    lv_area_t box;
    lv_obj_get_coords(static_cast<lv_obj_t *>(lv_event_get_current_target(event)), &box);
    lv_draw_rect_dsc_t ink;
    lv_draw_rect_dsc_init(&ink);
    ink.bg_color = lv_color_black();
    auto block = [&](int x, int y, int w, int h) {
        const int left = box.x1 + 3*x, top = box.y1 + 3*y;
        lv_area_t area = {left, top, left+3*w-1, top+3*h-1};
        lv_draw_rect(layer, &ink, &area);
    };
    const int beat = pet.asleep ? 0 : (lv_tick_get()/240)%2;
    block(2,4,13,8); block(3,2,2,2); block(12,2,2,2);
    block(5,12,10,2); block(14,9,4,3);
    block(17,7+beat,2,4); block(18,6+beat,2,2);
    block(4+beat,14,3,1); block(12-beat,14,3,1);
    ink.bg_color = lv_color_white();
    block(4,6,2,pet.asleep ? 1 : 2);
    block(11,6,2,pet.asleep ? 1 : 2);
    block(7,pet.food && pet.fun ? 10 : 9,3,1);
    block(6,pet.food && pet.fun ? 9 : 10,1,1);
    block(10,pet.food && pet.fun ? 9 : 10,1,1);
}

void Companion::show(UiContext &ctx, uint32_t now, bool entering)
{
    if (!panel) buildScreen(ctx);
    if (entering)
    {
        ctx.shell.hideAll();
        lv_obj_clear_flag(desktop, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(desktop);
        lv_display_trigger_activity(nullptr);
        redraw = true;
    }
    const uint32_t timeout = navigation["timeout"] | 120U;
    const bool game = page == Arcade && (arcade.mode == PocketArcade::Waiting ||
        arcade.mode == PocketArcade::Go || arcade.mode == PocketArcade::Reveal || arcade.mode == PocketArcade::Recall);
    if (timeout && !game && !playing && !app.mqtt().displayActive() &&
        lv_display_get_inactive_time(nullptr) >= timeout * 1000U)
    {
        app.requestState(UiState::Normal);
        return;
    }

    if (!redraw && now - painted < (page == Arcade ? 32U : 200U)) return;
    navigate(0);
    if (page == Pages) return;
    const char *menu = deskText("File  Edit  View  Special", "Fichier  Édition  Vue  Spécial",
        "Archivo  Editar  Ver  Especial", "Ablage  Bearb.  Ansicht  Spezial", "Archivio  Componi  Vista  Speciale");
    if (strcmp(lv_label_get_text(menuTitles), menu)) lv_label_set_text(menuTitles, menu);
    painted = now;
    redraw = false;
    auto caption = [&](int i, const char *text) {
        lv_label_set_text(lv_obj_get_child(buttons[i], 0), text);
        if (text[0]) lv_obj_clear_flag(buttons[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(buttons[i], LV_OBJ_FLAG_HIDDEN);
    };
    if (petSprite && page != Pet) lv_obj_add_flag(petSprite, LV_OBJ_FLAG_HIDDEN);
    const bool rgb = page == Checkup && testPage == 1;
    const bool reverse = page == Terminal || (rgb && swatches[testColor].dark);
    const auto paper = rgb ? lv_color_hex(swatches[testColor].color) :
        page == Terminal ? lv_color_black() : lv_color_white();
    const auto ink = reverse ? lv_color_white() : lv_color_black();
    lv_obj_set_style_bg_color(content, paper, 0);
    lv_obj_set_style_border_width(content, rgb ? 1 : 0, 0);
    lv_obj_set_style_border_color(content, lv_color_black(), 0);
    for (auto *label : {value, detail}) lv_obj_set_style_text_color(label, ink, 0);
    if (chart && page != History)
    {
        lv_obj_add_flag(chart, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(value, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(detail, LV_OBJ_FLAG_HIDDEN);
    }
    if (calendar && page != Month)
    {
        lv_obj_add_flag(calendar, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(value, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(detail, LV_OBJ_FLAG_HIDDEN);
    }
    const bool reading = page == Inbox || page == Dashboard || page == Agenda || page == News;
    if (reading && !networkText)
    {
        networkText = lv_label_create(panel);
        lv_obj_set_size(networkText, 256, 80);
        lv_obj_set_pos(networkText, 16, 29);
        lv_obj_set_style_text_font(networkText, &lv_font_chicago_8, 0);
        lv_obj_set_style_text_color(networkText, lv_color_black(), 0);
        lv_obj_set_style_text_align(networkText, LV_TEXT_ALIGN_CENTER, 0);
    }
    if (networkText)
    {
        auto visible = [](lv_obj_t *object, bool show) {
            if (show) lv_obj_clear_flag(object, LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
        };
        visible(networkText, reading);
        visible(value, !reading);
        visible(detail, !reading);
    }
    caption(3, tr("< Prev"));
    caption(5, tr("Next >"));
    if (page == Timers) return showTimers(now);
    caption(2, "");
    if (page == Outlook)
    {
        using P = PressureOutlook;
        const auto trend = outlook(history, app.weather().type() == WeatherSensorType::Bmp5xx);
        lv_label_set_text(title, tr("Barometer"));
        caption(0, ""); caption(1, tr("History"));
        char text[96];
        if (trend.state == P::Unavailable || trend.state == P::Learning)
        {
            lv_label_set_text(value, trend.state == P::Learning ? "3 h" : "--");
            lv_label_set_text(detail, tr(trend.state == P::Learning ? "Collecting data" : "Barometer required"));
        }
        else
        {
            snprintf(text, sizeof(text), "%+.1f", trend.delta / 10.0);
            lv_label_set_text(value, text);
            const char *hint = trend.state == P::Rising ? "Improvement likely" :
                trend.state == P::Falling ? "Change likely" : "Steady pressure";
            snprintf(text, sizeof(text), "hPa / 3 h   -   %.1f hPa\n%s", history.ago(0).gauge / 10.0, tr(hint));
            lv_label_set_text(detail, text);
        }
        return;
    }
    if (page == History)
    {
        showHistory();
        caption(0, app.settings().temperature_unit == UI_TEMPERATURE_FAHRENHEIT ? "F" : "C");
        caption(1, app.weather().type() == WeatherSensorType::Htu2x ? "%" : "hPa");
        caption(2, shortChart ? "24h" : "6h");
        return;
    }
    if (page == Month)
    {
        showCalendar();
        caption(0, "-1"); caption(1, tr("Today")); caption(2, "+1");
        return;
    }
    if (page == World)
    {
        caption(0, ""); caption(1, "");
        auto time = app.rtc().now();
        auto cities = world["cities"].as<JsonArrayConst>();
        if (cities.isNull() || !cities.size()) return;
        auto at = [&](JsonVariantConst city) {
            return (int(time.hour()) * 60 + time.minute() + (city["offset"] | 0) + 2880) % 1440;
        };
        auto city = cities[cityIndex % cities.size()];
        lv_label_set_text(title, city["name"] | "");
        if (app.rtc().valid())
            lv_label_set_text_fmt(value, "%02d:%02d", at(city)/60, at(city)%60);
        else lv_label_set_text(value, "--:--");
        char rows[150] = {};
        for (size_t i = 1; i < cities.size(); ++i)
        {
            auto other = cities[(cityIndex+i) % cities.size()];
            const size_t n = strlen(rows);
            snprintf(rows+n, sizeof(rows)-n, "%s  %02d:%02d\n",
                     other["name"] | "", at(other)/60, at(other)%60);
        }
        lv_label_set_text(detail, app.rtc().valid() ? rows : "");
        if (cities.size() > 1) caption(0, tr("Next"));
        return;
    }
    if (page == Countdown)
    {
        caption(0, ""); caption(1, "");
        auto target = deadline(countdown["target"] | "");
        auto current = app.rtc().now().unixtime();
        lv_label_set_text(title, target ? (countdown["title"] | "") : "Maclock Plus   /   Countdown");
        lv_label_set_text(detail, countdown["target"] | "");
        if (!target || !app.rtc().valid()) lv_label_set_text(value, "--:--");
        else if (target <= current) lv_label_set_text(value, "00:00:00");
        else
        {
            unsigned seconds = target - current;
            lv_label_set_text_fmt(value, "%02u:%02u:%02u", seconds / 3600 % 24, seconds / 60 % 60, seconds % 60);
            lv_label_set_text_fmt(detail, "%u d   /   %s", seconds / 86400, countdown["target"] | "");
        }
        return;
    }
    if (page == Arcade)
    {
        caption(0, ""); caption(1, "");
        using A = PocketArcade;
        arcade.advance(now);
        const auto mode = arcade.mode;
        lv_label_set_text(title, "Maclock   /   Pocket Arcade");
        if (mode == A::Waiting || mode == A::Go)
        {
            lv_label_set_text(value, mode == A::Waiting ? "..." : "GO!");
            lv_label_set_text(detail, "GO!  ->  STOP");
            caption(1, "STOP");
        }
        else if (mode == A::Reveal || mode == A::Recall)
        {
            char text[10] = {};
            for (unsigned i = 0; i < arcade.level; ++i)
                text[i] = mode == A::Reveal ? "ABC"[arcade.pattern[i]] : (i < arcade.cursor ? '+' : '?');
            lv_label_set_text(value, text);
            lv_label_set_text_fmt(detail, "%u / 9", unsigned(arcade.level));
            if (mode == A::Recall) { caption(0, "A"); caption(1, "B"); caption(2, "C"); }
        }
        else
        {
            caption(0, "Reflex"); caption(2, "Memory");
            if (mode == A::Result) lv_label_set_text_fmt(value, "%u ms", unsigned(arcade.time));
            else lv_label_set_text(value, mode == A::Early ? tr("Too soon!") : mode == A::Lost ?
                tr("Game over") : mode == A::Won ? "9 / 9 !" : "Play");
            lv_label_set_text_fmt(detail, "Reflex: %u ms    /    Memory: %u", unsigned(arcade.best), unsigned(arcade.level));
        }
        return;
    }
    if (page == Pet)
    {
        caption(0, ""); caption(1, "");
        lv_label_set_text(title, "Pixel   /   Pocket Pet");
        lv_label_set_text(value, "");
        if (!petSprite)
        {
            petSprite = lv_obj_create(panel);
            lv_obj_remove_style_all(petSprite);
            lv_obj_remove_flag(petSprite, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_remove_flag(petSprite, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_size(petSprite, 62, 46);
            lv_obj_add_event_cb(petSprite, drawPet, LV_EVENT_DRAW_MAIN, this);
        }
        lv_obj_clear_flag(petSprite, LV_OBJ_FLAG_HIDDEN);
        const int step = (now / 120) % 66;
        lv_obj_set_pos(petSprite, pet.asleep ? 104 : 4 + (step > 33 ? 66-step : step)*6, 24);
        lv_obj_invalidate(petSprite);
        lv_label_set_text_fmt(detail, "%s: %d / 10      %s: %d / 10", tr("Food"), pet.food, tr("Fun"), pet.fun);
        caption(0, tr("Feed")); caption(1, tr("Pet play")); caption(2, pet.asleep ? tr("Wake") : tr("Sleep"));
        return;
    }
    if (page == Terminal)
    {
        caption(0, ""); caption(1, "");
        lv_label_set_text(title, "maclock:~ $");
        caption(0, "sys"); caption(1, "net"); caption(2, "time");
        lv_label_set_text(value, terminalPage == 0 ? "> sys" : terminalPage == 1 ? "> net" : "> time");
        if (!terminalPage)
            lv_label_set_text_fmt(detail, "%s  v%s\nUP %u s    AUDIO %s\n%s",
                app.isLocal() ? "SIM" : MACLOCK_BOARD_ID, MACLOCK_VERSION, unsigned(now / 1000),
                app.audio().running() ? "ON" : "OFF", now % 1000 < 500 ? "_" : " ");
        else if (terminalPage == 1)
        {
            const auto wifi = app.wifi().snapshot();
            lv_label_set_text_fmt(detail, "IP %s\nRSSI %d dBm   MQTT %s", wifi.connected ? wifi.ip_address : "-",
                int(wifi.rssi), app.mqtt().snapshot().connected ? "ON" : "OFF");
        }
        else
        {
            const auto time = app.rtc().now();
            if (!app.rtc().valid()) lv_label_set_text(detail, "RTC --");
            else lv_label_set_text_fmt(detail, "%04d-%02d-%02d   %02d:%02d:%02d\nSYNC %u s",
                time.year(), time.month(), time.day(), time.hour(), time.minute(), time.second(),
                unsigned(app.rtc().ageSeconds()));
        }
        return;
    }
    if (page == Pranks)
    {
        caption(0, ""); caption(1, "");
        static const char *const quotes[][5] = {
            {"Disk full of ideas. Insert coffee.", "Disque plein d'idees. Inserez un cafe.", "Disco lleno de ideas. Inserta cafe.", "Zu viele Ideen. Kaffee einlegen.", "Troppe idee. Inserire caffe."},
            {"Mouse asleep. Please whisper.", "La souris dort. Chuchotez.", "El raton duerme. Susurra.", "Maus schlaeft. Bitte fluestern.", "Il mouse dorme. Piano!"},
            {"Monday not found. Retry Tuesday.", "Lundi introuvable. Reessayez mardi.", "Falta el lunes. Prueba el martes.", "Montag fehlt. Dienstag versuchen.", "Lunedi assente. Riprova martedi."},
            {"Clock is on a lunch break.", "Horloge en pause dejeuner.", "Reloj en pausa para comer.", "Uhr macht Mittagspause.", "Orologio in pausa pranzo."}
        };
        lv_label_set_text(title, "Maclock   /   ;-)   /   PARODY");
        lv_label_set_text_fmt(value, "!  #%u", 404U + joke);
        lv_label_set_text(detail, quotes[joke][ctx.settings.language]);
        caption(0, "OK"); caption(2, tr("Next"));
        return;
    }
    if (page == Jukebox)
    {
        caption(0, ""); caption(1, "");
        const size_t count = trackCount();
        if (track >= count) track = 0;
        const char *path = trackAt(track);
        lv_label_set_text_fmt(title, "Jukebox   %u / %u", count ? unsigned(track+1) : 0U, unsigned(count));
        const int bars = playing ? std::min<unsigned>(14, app.display().takePeak() / 2048) : 0;
        char meter[15] = {};
        memset(meter, '|', bars);
        lv_label_set_text(value, playing ? meter : "MP3");
        lv_label_set_text(detail, path ? path : "-");
        if (count) { caption(0, "|<<"); caption(1, playing ? tr("Stop") : tr("Play")); caption(2, ">>|"); }
        return;
    }
    if (page == Checkup)
    {
        caption(0, ""); caption(1, "");
        lv_label_set_text(title, tr("Diagnostics"));
        caption(0, "RGB"); caption(1, "I2C"); caption(2, tr("Sound"));
        if (rgb)
        {
            lv_label_set_text(value, swatches[testColor].code);
            lv_label_set_text_fmt(detail, "RGB   %u / %u", unsigned(testColor + 1), swatchCount);
        }
        else if (testPage == 2)
        {
            lv_label_set_text(value, "I2C");
            lv_label_set_text(detail, addresses[0] ? addresses : "--");
        }
        else
        {
            lv_label_set_text_fmt(value, "%d : %d", int(touch_last_x), int(touch_last_y));
            lv_label_set_text_fmt(detail, "FT6336 %s  /  ENC %d  /  F %d\nCLK %d   ALM %d   AUDIO %d",
                app.touchscreenAvailable() ? "OK" : "--", app.input().encoderPosition(),
                !digitalRead(GPIO_FLOPPY), !digitalRead(GPIO_CLOCK), !digitalRead(GPIO_ALARM),
                int(app.audio().running()));
        }
        return;
    }
    if (page == Agenda || page == News)
    {
        if (page == News && !network.news(secondFeed).items.count) secondFeed = !secondFeed;
        const auto &feed = page == Agenda ? network.calendar() : network.news(secondFeed);
        auto &index = page == Agenda ? agendaIndex : newsIndex;
        const unsigned count = feed.items.count;
        if (index >= count) index = 0;
        const char *name = page == Agenda ? deskText("Calendar", "Agenda", "Agenda", "Kalender", "Agenda")
                                          : (secondFeed ? "RSS 2" : "RSS 1");
        lv_label_set_text_fmt(title, "%s   %u/%u %s", name,
            count ? index + 1 : 0, count, feed.status && feed.status != 200 ? "!" : "");
        const auto &row = feed.items.rows[index];
        if (count) lv_label_set_text_fmt(networkText, "\n%s\n\n%s", row.detail, row.title);
        else lv_label_set_text(networkText, feed.url.length() ? "--" : "Maclock Plus / Web");
        caption(0, count > 1 ? "-" : "");
        caption(1, page == Agenda ? tr("Month") : network.news(!secondFeed).items.count ? (secondFeed ? "RSS 1" : "RSS 2") : "");
        caption(2, count > 1 ? "+" : "");
        return;
    }
    if (page == Dashboard)
    {
        const auto count = tileCount();
        if (tileIndex >= count) tileIndex = 0;
        const auto *tile = tileAt(tileIndex);
        shownTile = tile ? *tile : DashboardTile{};
        lv_label_set_text_fmt(title, "Home Assistant   %u/%u", count ? tileIndex + 1 : 0, count);
        const bool online = app.mqtt().brokerOnline();
        const bool control = online && shownTile.command[0];
        const char *feedback = !online ? "MQTT --" : sentAt && now - sentAt < 2000 ?
            (sent ? "OK" : "!") : "";
        lv_label_set_text_fmt(networkText, "\n%s\n\n%s\n\n%s",
            count ? shownTile.name : "Maclock Plus / Web",
            count ? app.mqtt().variable(shownTile.slot - 1) : "--", feedback);
        caption(0, control ? "ON" : "");
        caption(1, count > 1 ? tr("Next") : "");
        caption(2, control ? "OFF" : "");
        return;
    }
    if (page == Inbox)
    {
        const auto &history = app.mqtt().history();
        if (inboxIndex >= history.size()) inboxIndex = 0;
        const auto *entry = history.at(inboxIndex);
        displayedMessage = entry ? entry->serial : 0;
        lv_label_set_text_fmt(title, "%s   %u/%u   * %u",
            deskText("Inbox", "Messages", "Bandeja", "Postfach", "Messaggi"),
            entry ? inboxIndex + 1 : 0, history.size(), history.unread());
        if (entry)
            lv_label_set_text_fmt(networkText, "%s%s%s\n\n%s", entry->read ? "" : "* ",
                entry->message.high ? "! " : "", entry->message.title, entry->message.message);
        else lv_label_set_text(networkText, "--");
        caption(0, history.size() > 1 ? "-" : "");
        caption(1, entry && !entry->read ? deskText("Read", "Lu", "Leído", "Gelesen", "Letto") : "");
        caption(2, history.size() > 1 ? "+" : "");
        return;
    }
    if (page == Focus)
    {
        lv_label_set_text(title, "Pomodoro");
        const auto seconds = static_cast<unsigned>((focus.remaining + 999) / 1000);
        lv_label_set_text_fmt(value, "%02u:%02u", seconds / 60, seconds % 60);
        lv_label_set_text_fmt(detail, "%s   %u / %u", focus.completed == focus.goal ? "OK" :
            (focus.onBreak ? tr("Break") : tr("Focus")), unsigned(focus.completed), unsigned(focus.goal));
        caption(0, focus.running ? tr("Pause") : tr("Start"));
        caption(1, tr("Reset"));
    }
}

void Companion::press(unsigned key)
{
    redraw = true;
    if (key == 4) { app.requestState(UiState::Normal); return; }
    if (key == 3 || key == 5) { navigate(key == 3 ? -1 : 1); return; }
    if (key >= 3 || !available(page)) return;
    if (page == Timers)
    {
        auto &timer = app.timer();
        if (key == 0) timerIndex = (timerIndex + 1) % kTimerCount;
        else if (key == 2) timer.cancel(timerIndex);
        else if (timer.active(timerIndex)) timer.togglePause(timerIndex, millis());
        else timer.start(timer.selectedMinutes(timerIndex), timerIndex);
        return;
    }
    if (page == Agenda || page == News)
    {
        if (page == Agenda && key == 1) { openAction("month"); return; }
        if (page == News && key == 1) { secondFeed = !secondFeed; newsIndex = 0; return; }
        const auto &feed = page == Agenda ? network.calendar() : network.news(secondFeed);
        auto &index = page == Agenda ? agendaIndex : newsIndex;
        const unsigned count = feed.items.count;
        if (count) index = (index + (key == 0 ? count - 1 : 1)) % count;
        return;
    }
    if (page == Dashboard && key < 3)
    {
        if (key == 1) { ++tileIndex; sentAt = 0; }
        else { sent = network.send(shownTile, key == 0); sentAt = millis(); }
        return;
    }
    if (page == Inbox && key < 3)
    {
        auto &history = app.mqtt().history();
        if (key == 1) history.mark(displayedMessage);
        else if (history.size())
            inboxIndex = (inboxIndex + (key == 0 ? history.size() - 1 : 1)) % history.size();
        return;
    }
    if (page == Outlook) { showGauge = true; openAction("history"); return; }
    if (page == History)
    {
        if (key == 2) shortChart = !shortChart;
        else showGauge = key == 1;
        return;
    }
    if (page == Month)
    {
        followToday = key == 1;
        selectedDay = 0;
        if (!followToday) month.step(key == 0 ? -1 : 1);
        return;
    }
    if (page == World)
    {
        if (world["cities"].size()) cityIndex = (cityIndex + 1) % world["cities"].size();
        return;
    }
    if (page == Arcade)
    {
        arcade.press(key, millis(), random(30000));
        return;
    }
    if (page == Pet)
    {
        pet.care(key);
        return;
    }
    if (page == Terminal)
    {
        terminalPage = key;
        return;
    }
    if (page == Pranks)
    {
        if (key == 0) app.requestState(UiState::Normal);
        else joke = (joke + 1) % 4;
        return;
    }
    if (page == Jukebox)
    {
        const size_t count = trackCount();
        if (!count) return;
        if (key == 1 && playing) { stopPlaylist(); return; }
        if (key != 1) track = (track + (key == 0 ? count - 1 : 1)) % count;
        playTrack();
        return;
    }
    if (page == Checkup)
    {
        if (key == 0)
        {
            testColor = testPage == 1 ? (testColor + 1) % swatchCount : 0;
            testPage = 1;
        }
        if (key == 1)
        {
            addresses[0] = 0;
            for (auto address : {0x18, 0x38, 0x40, 0x47, 0x50, 0x68})
                if (app.i2cBus().present(address))
                {
                    const size_t n = strlen(addresses);
                    snprintf(addresses+n, sizeof(addresses)-n, "0x%02X ", unsigned(address));
                }
            testPage = 2;
        }
        if (key == 2)
        {
            testPage = 0;
            app.audio().play("/quack.mp3", 40);
        }
        return;
    }
    if (page == Focus)
    {
        if (key == 1) focus.reset();
        else if (focus.running) { focus.advance(millis()); focus.running = false; }
        else focus.start(millis());
    }
}

void Companion::hide(bool suspended)
{
    app.display().cancelHeldTouch();
    stopPlaylist();
    if (!suspended)
    {
        page = Pages;
        allApps = true;
        testPage = 0;
        arcade.mode = PocketArcade::Menu;
    }
    if (desktop) lv_obj_add_flag(desktop, LV_OBJ_FLAG_HIDDEN);
}
