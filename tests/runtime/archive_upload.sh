#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Idesktop/compat/include -Iinclude tests/runtime/archive_upload.cpp -o "$binary"
"$binary"
