#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -DMACLOCK_LOCAL -Idesktop/compat/include -Iinclude tests/runtime/wifi_station.cpp src/wifi_mode.cpp src/wifi_service.cpp src/wifi_station_task.cpp -o "$binary"
"$binary"
