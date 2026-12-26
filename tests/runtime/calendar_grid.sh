#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Iinclude tests/runtime/calendar_grid.cpp -o "$binary"
"$binary"
