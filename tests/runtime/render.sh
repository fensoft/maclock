#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -pthread -DMACLOCK_LOCAL -Idesktop/compat/include -Iinclude tests/runtime/render.cpp -o "$binary"
"$binary"
