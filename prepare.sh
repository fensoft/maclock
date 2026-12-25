#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
archive=minivmac-36.04.src.tgz
expected=9b7343cec87723177a203e69ad3baf20f49b4e8f03619e366c4bf2705167dfa4
url="https://www.gryphel.com/d/minivmac/minivmac-36.04/$archive"
export LC_ALL=C
shopt -s nullglob
patches=(patches/*.patch)

digest() {
    if command -v sha256sum >/dev/null; then sha256sum "$@" | awk '{print $1}'
    else shasum -a 256 "$@" | awk '{print $1}'
    fi
}

stamp=$(
    {
        printf '%s\n' "$expected"
        digest prepare.sh
        for file in "${patches[@]}"; do printf '%s\n' "$file"; digest "$file"; done
    } | digest
)
if [[ -e src/minivmac ]]; then
    if [[ -f src/minivmac/src/MINEM68K.c && -f src/minivmac/.prepared &&
          $(cat src/minivmac/.prepared) == "$stamp" ]]; then
        exit 0
    fi
    echo "Stale or unverified src/minivmac. Move it aside outside src, then rerun prepare.sh." >&2
    exit 1
fi

work=$(mktemp -d ./.prepare.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
if [[ ! -f $archive ]]; then
    curl -fsSL --retry 2 --proto '=https' --proto-redir '=https' "$url" -o "$work/archive"
    [[ $(digest "$work/archive") == "$expected" ]] || { echo "Invalid download checksum" >&2; exit 1; }
    mv "$work/archive" "$archive"
fi
[[ $(digest "$archive") == "$expected" ]] || { echo "Unexpected checksum: $archive" >&2; exit 1; }
mkdir "$work/src"
tar -xzf "$archive" -C "$work/src"
for file in "${patches[@]}"; do
    patch -p0 -f -F 0 -d "$work" < "$file"
done
test -s "$work/src/minivmac/src/MINEM68K.c"
printf '%s\n' "$stamp" > "$work/src/minivmac/.prepared"
mv "$work/src/minivmac" src/minivmac
