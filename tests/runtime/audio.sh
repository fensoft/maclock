#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Iinclude -Idesktop/compat/include tests/runtime/audio.cpp -o "$binary"
"$binary"
