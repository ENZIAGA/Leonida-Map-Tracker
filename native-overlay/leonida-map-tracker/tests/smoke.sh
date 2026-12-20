#!/usr/bin/env bash
# Loads the built mod (build.sh first) into tests/smoke_host.cpp, a stand-in for PengVIn, and runs it without
# the game, once per language the mod starts in (it follows LANG on a first start). The menu as the overlay drew
# it is left in build/smoke_menu.rgba for English, build/smoke_menu-<language>.rgba for the others (1920x1080 RGBA).
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="$here/build"
# The mod to load: build.sh's, or another layout of it (MOD_DIR, tests/stage_like_launcher.sh)
mod="${MOD_DIR:-$here/dist/leonida-map-tracker}"
mkdir -p "$out"
"${CXX:-g++}" -std=c++20 -O1 -g -I"$here/sdk" "$here/tests/smoke_host.cpp" -o "$out/smoke_host" -ldl -lpthread
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for lang in en_US fr_FR ru_RU zh_CN; do
    echo "== $lang"
    data="$tmp/données-$lang"  # a folder name beyond ASCII, as players' homes may have
    mkdir "$data"
    picture="$out/smoke_menu-${lang%_*}.rgba"
    [[ "$lang" == en_US ]] && picture="$out/smoke_menu.rgba"
    LC_ALL= LC_MESSAGES= LANG="$lang.UTF-8" timeout 120 "$out/smoke_host" "$mod" "$data" "$picture"
done
