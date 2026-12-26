#pragma once

// RTC range. Position zero is Monday of the first displayed week.
class CalendarGrid
{
    int index = 0;
public:
    void go(int year, int month)
    {
        if (year >= 2000 && year <= 2099 && month >= 1 && month <= 12)
            index = (year - 2000) * 12 + month - 1;
    }
    void step(int direction)
    {
        if ((direction == -1 && index > 0) || (direction == 1 && index < 1199))
            index += direction;
    }
    int year() const { return 2000 + index / 12; }
    int month() const { return 1 + index % 12; }
    int days() const
    {
        static constexpr int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        return lengths[month()-1] + (month() == 2 && year()%4 == 0);
    }
    int first() const
    {
        static constexpr int prior[] = {0,31,59,90,120,151,181,212,243,273,304,334};
        const int years = year() - 2000;
        return (5 + years * 365 + (years+3)/4 + prior[month()-1] +
                (month() > 2 && year()%4 == 0)) % 7;
    }
    int dayAt(int cell) const
    {
        const int day = cell - first() + 1;
        return day >= 1 && day <= days() ? day : 0;
    }
};
