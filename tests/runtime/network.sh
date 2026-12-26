#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Iinclude -Idesktop/compat/include tests/runtime/network.cpp src/plus_calendar.cpp src/plus_headlines.cpp -o "$binary"
"$binary"
