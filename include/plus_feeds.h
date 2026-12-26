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
bool readCalendar(char *body, uint32_t now, int offsetMinutes, FeedRows &out);
