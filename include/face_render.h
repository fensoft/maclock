#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace face_render
{
struct TapTarget
{
    const char *action;
    int32_t x, y, width, height;
};

// Project layers are painted back to front. Only an actionable, currently
// visible layer can take a tap, so decorations never mask shortcuts below.
template <typename TargetAt>
inline const char *tapActionAt(int32_t x, int32_t y, size_t count, TargetAt targetAt)
{
    if (x < 0 || y < 0 || x >= 304 || y >= 224) return nullptr;
    while (count)
    {
        const auto target = targetAt(--count);
        if (target.action && x >= target.x && y >= target.y &&
            x < target.x + target.width && y < target.y + target.height)
            return target.action;
    }
    return nullptr;
}

inline size_t spriteFrame(uint32_t elapsed, const uint16_t *delays, size_t count)
{
    uint32_t duration = 0;
    for (size_t i = 0; i < count; ++i) duration += delays[i];
    if (!duration) return 0;
    elapsed %= duration;
    for (size_t i = 0; i < count; ++i)
    {
        if (elapsed < delays[i]) return i;
        elapsed -= delays[i];
    }
    return 0;
}

// All layers use one monotonic phase origin. A triangular slide and a
// parabolic bounce have identical endpoints, including for negative travel.
inline int motionOffset(uint32_t elapsed, uint16_t period, int distance, bool bounce)
{
    if (!period) return 0;
    const uint32_t phase = elapsed % period;
    const float t = float(phase) / period;
    const float progress = bounce ? 4 * t * (1 - t) : (t < 0.5f ? t * 2 : 2 - t * 2);
    return int(progress * distance + (distance < 0 ? -0.5f : 0.5f));
}

struct Variant
{
    char program[192];
    bool blink;
};

inline const Variant *select(const Variant *variants, size_t count, uint32_t bucket)
{
    return count ? &variants[bucket % count] : nullptr;
}

enum class Key : uint8_t
{
    Unknown,
    Time,
    TimeMin,
    TimeSeconds,
    Minute,
    MinuteTens,
    MinuteOnes,
    Second,
    SecondTens,
    SecondOnes,
    Hour,
    HourTens,
    HourOnes,
    Meridiem,
    Date,
    Newline,
    City,
    Weather,
    WeatherAsset,
    WeekdayShort,
    InternalTemp,
    ExternalTemp,
    TemperatureUnit,
    TimerRemaining,
    ExternalMin,
    ExternalMax,
    Mqtt1, Mqtt2, Mqtt3, Mqtt4, Mqtt5, Mqtt6,
};

// Localized templates use '{' followed by one nonzero opcode. The encoding
// never grows, so it fits the existing per-layer buffers, including UTF-8.
inline bool compile(char *source)
{
    static const char *const names[] = {
        "time",
        "time_min",
        "time_seconds",
        "minute",
        "minute_tens",
        "minute_ones",
        "second",
        "second_tens",
        "second_ones",
        "hour",
        "hour_tens",
        "hour_ones",
        "meridiem",
        "date",
        "newline",
        "city",
        "weather",
        "weather_asset",
        "weekday_short",
        "internal_temp",
        "external_temp",
        "temperature_unit",
        "timer_remaining",
        "external_min",
        "external_max",
        "mqtt.1", "mqtt.2", "mqtt.3", "mqtt.4", "mqtt.5", "mqtt.6",
    };
    char *out = source;
    while (*source)
    {
        if (*source != '{')
        {
            *out++ = *source++;
            continue;
        }
        char *end = strchr(++source, '}');
        if (!end)
            return false;
        *end = 0;
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        {
            if (!strcmp(source, names[i]))
            {
                *out++ = '{';
                *out++ = static_cast<char>(i + 1);
                break;
            }
        }
        source = end + 1;
    }
    *out = 0;
    return true;
}

enum Flag : uint8_t
{
    Rtc = 1, Weather = 2, Wifi = 4, Timer = 8, Alarm = 16, Seconds = 32, Floppy = 64
};

struct Condition
{
    uint8_t required, forbidden;

    bool matches(uint8_t flags) const
    {
        return (flags & required) == required && !(flags & forbidden);
    }
};

inline Condition condition(const char *expression)
{
    static const char *const names[] = {
        "rtc_available", "weather_available", "wifi_available", "timer_active",
        "alarm_active", "show_time_seconds", "floppy_inserted"
    };
    Condition result = {};
    while (expression && *expression)
    {
        const char *next = strstr(expression, " and ");
        const size_t size = next ? static_cast<size_t>(next - expression) : strlen(expression);
        char term[64] = {};
        if (size >= sizeof(term))
            return {Rtc, Rtc};
        memcpy(term, expression, size);
        bool expected = term[0] != '!';
        char *name = term + (expected ? 0 : 1);
        if (char *suffix = strchr(name, ' '))
        {
            if (!strcmp(suffix, " == false") || !strcmp(suffix, " != true"))
                expected = !expected;
            else if (strcmp(suffix, " == true") && strcmp(suffix, " != false"))
                return {Rtc, Rtc};
            *suffix = 0;
        }
        uint8_t flag = 0;
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
            if (!strcmp(name, names[i]))
                flag = 1U << i;
        if (!flag)
            return {Rtc, Rtc};
        (expected ? result.required : result.forbidden) |= flag;
        expression = next ? next + 5 : nullptr;
    }
    return result;
}

template <typename T>
bool changed(T &previous, T next)
{
    if (previous == next)
        return false;
    previous = next;
    return true;
}

class DmaTransfer
{
public:
    template <typename Panel>
    void start(Panel &panel, int x, int y, unsigned width, unsigned height, uint16_t *pixels)
    {
        finish(panel);
        panel.startWrite();
        panel.setAddrWindow(x, y + 16, width, height);
        const bool swap = panel.getSwapBytes();
        panel.setSwapBytes(true);
        panel.pushPixelsDMA(pixels, width * height);
        panel.setSwapBytes(swap);
        pending_ = true;
    }

    template <typename Panel>
    void finish(Panel &panel)
    {
        if (!pending_) return;
        panel.dmaWait();
        panel.endWrite();
        pending_ = false;
    }

private:
    bool pending_ = false;
};

// LVGL's PNG decoder needs a cache slot large enough for any accepted
// upload (1 MiB decoded); below this headroom, leave caching disabled.
constexpr uint32_t cacheBytes(size_t freePsram)
{
    return freePsram >= (4U << 20) ? (1U << 20) : 0;
}

constexpr bool pauseClock(int pwm, bool steadyClock, bool wake)
{
    return pwm == 0 && steadyClock && !wake;
}

constexpr bool holdPhoto(unsigned phase, uint32_t now, uint32_t due)
{
    return phase >= 16 && static_cast<int32_t>(now - due) < 0;
}

constexpr unsigned frameMs(bool secondsHand, bool continuous)
{
    return secondsHand && continuous ? 20 : 100;
}

template <size_t N>
bool imagePath(char (&path)[N], const char *face, const char *asset)
{
    const int length = snprintf(path, N, "S:/clockface/%s/%s", face, asset);
    return length > 0 && static_cast<size_t>(length) < N;
}

// LVGL paths carry a drive prefix; only probe LittleFS on a source change.
template <typename Exists>
bool changedImage(const char *current, const char *candidate, Exists exists)
{
    return strcmp(current, candidate) && exists(candidate + 2);
}
}
