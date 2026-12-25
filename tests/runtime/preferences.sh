#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Idesktop/compat/include -Iinclude tests/runtime/preferences.cpp -o "$binary"
"$binary"
