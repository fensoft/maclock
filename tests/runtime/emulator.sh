#!/bin/sh
set -eu
binary=$(mktemp)
trap 'rm -f "$binary"' EXIT
for kib in 4 8 16; do
    c++ -std=c++17 -DMINIVMAC_CACHE_KIB="$kib" -Iinclude tests/runtime/emulator.cpp -o "$binary"
    "$binary"
done
