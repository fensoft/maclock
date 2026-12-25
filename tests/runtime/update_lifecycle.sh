#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -DMACLOCK_LOCAL -Idesktop/compat/include -Iinclude tests/runtime/update_lifecycle.cpp src/update_worker.cpp -o "$binary"
"$binary"
