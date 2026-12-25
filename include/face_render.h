#pragma once
#include <string.h>

namespace face_render
{
// LVGL paths carry a drive prefix; only probe LittleFS on a source change.
template <typename Exists>
bool changedImage(const char *current, const char *candidate, Exists exists)
{
    return strcmp(current, candidate) && exists(candidate + 2);
}
}
