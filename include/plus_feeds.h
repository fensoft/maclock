#pragma once
#include <stdint.h>
#include <stddef.h>

struct FeedRow
{
    char title[129] = {};
    char detail[40] = {};
    uint32_t start = 0, end = 0;
    bool allDay = false;
};

struct FeedRows
{
    static constexpr unsigned capacity = 8;
    unsigned count = 0;
    FeedRow rows[capacity];
};

using FeedReader = bool (*)(char *body, uint32_t now, int offsetMinutes, FeedRows &out);
// LVGL and the panel JSON encoder both require valid UTF-8. Reject broken
// feeds before using sequence lengths to truncate a title at a byte limit.
inline bool validFeedText(const char *text)
{
    const auto *p = reinterpret_cast<const unsigned char *>(text);
    while (*p)
    {
        const unsigned lead = *p++;
        if (lead < 128) continue;
        if (lead < 0xc2 || lead > 0xf4) return false;
        if ((lead == 0xe0 && *p < 0xa0) || (lead == 0xed && *p >= 0xa0) ||
            (lead == 0xf0 && *p < 0x90) || (lead == 0xf4 && *p >= 0x90)) return false;
        for (int i = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3; i; --i)
            if ((*p++ & 0xc0) != 0x80) return false;
    }
    return true;
}

bool readCalendar(char *body, uint32_t now, int offsetMinutes, FeedRows &out);
bool readHeadlines(char *body, uint32_t now, int offsetMinutes, FeedRows &out);
