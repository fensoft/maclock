#pragma once
#include <stdio.h>
#include <string.h>

namespace face_render
{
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
