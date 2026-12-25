#include "weather_transport.h"
#include <cassert>
#include <cstring>
int main()
{
    assert(!strncmp(weather::geocoding, "https://geocoding-api.open-meteo.com/", 37));
    assert(!strncmp(weather::forecast, "https://api.open-meteo.com/", 27));
    assert(!weather::clockReady(1704067199));
    assert(weather::clockReady(1704067200));
}
