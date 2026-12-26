#include "plus_feeds.h"
#include <cstring>

namespace
{
// Work in the same local-wall-time epoch as the RTC. Only a trailing Z
// receives the configured offset. Floating times are already wall time.
uint32_t parseTime(const char *text, int offset)
{
    const size_t n = strlen(text);
    if (n != 8 && n != 15 && n != 16) return 0;
    for (unsigned i = 0; i < n; ++i)
        if (i == 8 ? text[i] != 'T' : i == 15 ? text[i] != 'Z' : text[i] < '0' || text[i] > '9')
            return 0;
    auto pair = [text](int i) { return (text[i] - '0') * 10 + text[i+1] - '0'; };
    if (pair(0) != 20) return 0;
    const int year = pair(2), month = pair(4), day = pair(6);
    const int days[] = {31, 28 + (year % 4 == 0), 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12 || day < 1 || day > days[month-1]) return 0;
    unsigned elapsed = 365 * year + (year + 3) / 4 + day - 1;
    for (int i = 1; i < month; ++i) elapsed += days[i-1];
    const uint32_t midnight = 946684800U + elapsed * 86400U;
    if (n == 8) return midnight;
    if (pair(9) > 23 || pair(11) > 59 || pair(13) > 59) return 0;
    return midnight + pair(9) * 3600 + pair(11) * 60 + pair(13) + (n == 16 ? offset * 60 : 0);
}

void insert(FeedRows &out, const FeedRow &event)
{
    unsigned i = 0;
    while (i < out.count && out.rows[i].start <= event.start) ++i;
    if (i == FeedRows::capacity) return;
    if (out.count < FeedRows::capacity) ++out.count;
    for (unsigned j = out.count - 1; j > i; --j) out.rows[j] = out.rows[j-1];
    out.rows[i] = event;
}

void summary(FeedRow &event, const char *text)
{
    size_t n = 0;
    while (*text && n + 1 < sizeof(event.title))
    {
        char c = *text++;
        if (c == '\\' && *text)
        {
            c = *text++;
            if (c == 'n' || c == 'N') c = ' ';
        }
        event.title[n++] = static_cast<unsigned char>(c) < 32 ? ' ' : c;
    }
    while (n && (*text & 0xc0) == 0x80) { --n; --text; }
    event.title[n] = 0;
}
}

bool readCalendar(char *body, uint32_t now, int offsetMinutes, FeedRows &out)
{
    out.count = 0;
    if (!validFeedText(body)) return false;
    // Unfold in place before splitting properties. No heap-backed lines and no
    // processing of embedded alarm actions, attachments or external resources.
    char *dest = body;
    for (char *p = body; *p; ++p)
    {
        if (*p == '\r') continue;
        if (*p == '\n' && (p[1] == ' ' || p[1] == '\t')) { ++p; continue; }
        *dest++ = *p;
    }
    *dest = 0;
    bool calendar = false, inEvent = false, cancelled = false;
    unsigned nested = 0;
    FeedRow event;
    char *cursor = body;
    while (cursor && *cursor)
    {
        char *line = cursor;
        cursor = strchr(line, '\n');
        if (cursor) *cursor++ = 0;
        if (!strcmp(line, "BEGIN:VCALENDAR")) calendar = true;
        else if (!strcmp(line, "END:VCALENDAR")) return calendar && !inEvent;
        else if (!strcmp(line, "BEGIN:VEVENT") && calendar)
        {
            if (inEvent) return false;
            inEvent = true;
            event = {};
            cancelled = false;
        }
        else if (!inEvent) continue;
        else if (!strcmp(line, "END:VEVENT"))
        {
            if (nested) return false;
            if (!event.end) event.end = event.start + (event.allDay ? 86400U : 60U);
            if (!cancelled && event.start && event.end > event.start && event.end > now && event.title[0])
                insert(out, event);
            inEvent = false;
        }
        else if (!strncmp(line, "BEGIN:", 6)) ++nested;
        else if (nested && !strncmp(line, "END:", 4)) --nested;
        else if (!nested)
        {
            char *value = strchr(line, ':');
            if (!value) continue;
            *value++ = 0;
            if (char *params = strchr(line, ';')) *params = 0;
            if (!strcmp(line, "SUMMARY")) summary(event, value);
            else if (!strcmp(line, "DTSTART"))
            {
                event.start = parseTime(value, offsetMinutes);
                event.allDay = strlen(value) == 8;
            }
            else if (!strcmp(line, "DTEND")) event.end = parseTime(value, offsetMinutes);
            else if (!strcmp(line, "STATUS") && !strcmp(value, "CANCELLED")) cancelled = true;
        }
    }
    return false;
}
