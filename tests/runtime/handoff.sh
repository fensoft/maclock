#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Idesktop/compat/include -Iinclude tests/runtime/handoff.cpp -o "$binary"
"$binary"
