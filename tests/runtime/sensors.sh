#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -O3 -ffast-math -Idesktop/compat/include -Iinclude \
    -DI2C_SDA=16 -DI2C_SCL=15 -DTOUCH_FT6336_INT=17 -DTOUCH_FT6336_RST=18 \
    tests/runtime/sensors.cpp src/FT6336.cpp src/touch.cpp src/weather_service.cpp -o "$binary"
"$binary"
