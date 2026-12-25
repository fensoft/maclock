#pragma once
#include <stdint.h>

namespace weather
{
constexpr char geocoding[] = "https://geocoding-api.open-meteo.com/v1/search?name=";
constexpr char forecast[] = "https://api.open-meteo.com/v1/forecast";
inline bool clockReady(int64_t epoch) { return epoch >= 1704067200; }
}
