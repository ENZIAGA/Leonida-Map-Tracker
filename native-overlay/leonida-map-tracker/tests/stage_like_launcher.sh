#!/usr/bin/env bash
# Lays the mod out as PengVIn's launcher installs it from a link to native-overlay/leonida-map-tracker (its mod_browser.rs,
# stage_package and skip_runtime_entry): the folder's entries but src, tests, third_party, target, build.rs,
# Cargo.*, dotfiles and .md files other than README.md, then mod.toml and the library cargo built.
# Usage: tests/stage_like_launcher.sh <library built by cargo> <destination folder>
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
lib="$1"
dest="$2"
library="$(sed -n 's/^library = "\(.*\)"/\1/p' "$here/mod.toml")"

rm -rf "$dest"
mkdir -p "$dest"
shopt -s dotglob nullglob
for entry in "$here"/*; do
    name="$(basename "$entry")"
    lower="${name,,}"
    if [[ "$lower" != readme.md ]]; then
        [[ "$name" == .* || "$name" == *.md ]] && continue
        case "$name" in
            src|port|upstream|third_party|target|compat|crates|tests|Cargo.toml|Cargo.lock|build.rs|mod.toml) continue ;;
            "$library"|"$library.disabled") continue ;;
        esac
    fi
    cp -r "$entry" "$dest/"
done
cp "$here/mod.toml" "$dest/"
cp "$lib" "$dest/$library"

# What the launcher's install must hold for the mod to run, and only PengVIn's entry point exported
for need in "$library" mod.toml fonts/NotoSans-Regular.ttf LeonidaMap/data/mapgenie.json LeonidaMap/icons/neon_atlas.png LICENSE; do
    [[ -e "$dest/$need" ]] || { echo "error: $need missing from the installed mod" >&2; exit 1; }
done
exported="$(nm -D --defined-only "$dest/$library" | awk '$2 ~ /^[TDBVW]$/ {print $3}')"
if [[ "$exported" != "pengvin_mod_entry" ]]; then
    echo "error: the library must export only pengvin_mod_entry, it exports:" >&2
    echo "$exported" >&2
    exit 1
fi
echo "Laid out $dest"
