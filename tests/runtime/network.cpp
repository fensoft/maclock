#include "face_render.h"
#include "mqtt_variables.h"
#include "mqtt_history.h"
#include "mqtt_dashboard.h"
#include "plus_http.h"
#include "plus_feeds.h"
#include <cassert>
#include <cstring>

int main()
{
    char text[] = "{mqtt.1}:{mqtt.6}";
    assert(face_render::compile(text));
    assert(strlen(text) == 5 && text[0] == '{' && text[2] == ':' && text[3] == '{');
    assert(text[4] - text[1] == 5);
    MqttVariables data;
    assert(!MqttVariables::validTopic("house/#") && !MqttVariables::validTopic("maclock/a"));
    strcpy(data.topics[0], "house/temperature");
    data.update("house/temperature", "21.5", 4);
    assert(!strcmp(data.value(0), "21.5") && !strcmp(data.value(1), "--"));
    data.update("house/temperature", "a\0b", 3);
    assert(!strcmp(data.value(0), "--"));

    MqttHistory log;
    MqttMessage message;
    for (unsigned i = 1; i <= 10; ++i)
    {
        message.message[0] = 'a' + i;
        log.add(message);
    }
    assert(log.size() == 8 && log.unread() == 8 && !log.mark(1));
    assert(log.at(0)->message.message[0] == 'k' && !log.at(8));
    assert(log.mark(log.at(0)->serial) && log.unread() == 7);
    log.clear();
    assert(!log.size() && !log.unread());

    DashboardTile tile;
    assert(tile.assign("Lamp", 2, "lamp/set"));
    assert(tile.matches("Lamp", 2, "lamp/set") && !tile.matches("Old", 2, "lamp/set"));
    assert(!tile.assign("", 1, "lamp/set"));
    assert(!tile.assign("Lamp", 7, "lamp/set"));
    assert(!tile.assign("Lamp", 2, "maclock/simulator/reboot"));
    assert(PlusHttp::validUrl("https://home.example/api?a=123"));
    assert(PlusHttp::validUrl("http://127.0.0.1:8080/action"));
    for (auto bad : {"http://", "ftp://host", "https://a:b@host/", "http://host:0",
                     "http://a:100000", "http://a\nHost:b", "https:///empty"})
        assert(!PlusHttp::validUrl(bad));
    FeedRows calendar;
    char events[] = "BEGIN:VCALENDAR\r\n"
        "BEGIN:VEVENT\r\nSUMMARY:Late\r\nDTSTART:20240229T220000Z\r\nEND:VEVENT\r\n"
        "BEGIN:VEVENT\r\nDTSTART;VALUE=DATE:20240229\r\nSUMMARY:Team\\, re\r\n view\r\nEND:VEVENT\r\n"
        "BEGIN:VEVENT\nSUMMARY:Invalid\nDTSTART:20240230T120000\nEND:VEVENT\n"
        "BEGIN:VEVENT\nSUMMARY:Old\nDTSTART:20230101T120000\nEND:VEVENT\n"
        "BEGIN:VEVENT\nSUMMARY:Cancelled\nSTATUS:CANCELLED\nDTSTART:20250301T120000\nEND:VEVENT\n"
        "END:VCALENDAR\r\n";
    assert(readCalendar(events, 1709208000, 120, calendar));
    assert(calendar.count == 2 && calendar.rows[0].allDay);
    assert(!strcmp(calendar.rows[0].title, "Team, review"));
    assert(calendar.rows[1].start == 1709251200);
    char broken[] = "BEGIN:VCALENDAR\nBEGIN:VEVENT\nSUMMARY:no";
    assert(!readCalendar(broken, 0, 0, calendar));
}
