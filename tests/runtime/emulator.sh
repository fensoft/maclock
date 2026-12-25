#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
c++ -std=c++17 -Iinclude tests/runtime/emulator.cpp -o "$binary"
"$binary"
