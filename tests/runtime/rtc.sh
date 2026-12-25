#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Idesktop/compat/include -Iinclude tests/runtime/rtc.cpp src/rtc_service.cpp -o "$binary"
"$binary"
