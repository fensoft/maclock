#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Iinclude tests/runtime/weather_history.cpp -o "$binary"
"$binary"
