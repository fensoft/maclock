#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace face_render
{
template <typename T>
bool changed(T &previous, T next)
{
    if (previous == next)
        return false;
    previous = next;
    return true;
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
