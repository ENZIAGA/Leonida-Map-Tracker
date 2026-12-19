"""Prepares markers.<code>.json, the marker texts of a language to translate (see TRADUIRE.md).

    python scripts/make_marker_template.py es [--data assets/data]

Every group, category and marker of mapgenie.json is listed with its English text, and each marker
keeps that English under "source" (a reference, never translated). On a new run, a text that differs
from its "source" counts as translated and is kept; one still equal to it follows the new English;
markers no longer in the data are dropped. The "gamersky" part, when there is one, is kept as it is.
"""

import argparse
import json
import sys
from pathlib import Path

from split_marker_texts import write_markers_file

ROOT = Path(__file__).resolve().parent.parent


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("code", help="language code, as the name of data/lang/<code>.txt (es, de, pt-BR...)")
    parser.add_argument("--data", type=Path, default=ROOT / "assets" / "data", help="folder of mapgenie.json")
    args = parser.parse_args(argv)

    dataset = json.loads((args.data / "mapgenie.json").read_text(encoding="utf-8-sig"))
    target = args.data / f"markers.{args.code}.json"
    old = json.loads(target.read_text(encoding="utf-8-sig")) if target.exists() else {}
    old_groups, old_categories = old.get("groups", {}), old.get("categories", {})
    old_markers = old.get("markers", {})

    groups, categories, markers = {}, {}, {}
    for group in dataset.get("groups", []):
        groups[group["name"]] = old_groups.get(group["name"], group["name"])
        for category in group.get("categories", []):
            categories[category["name"]] = old_categories.get(category["name"], category["name"])
    for category in dataset.get("categories", []):
        categories[category["name"]] = old_categories.get(category["name"], category["name"])
    for marker in dataset.get("markers", []):
        key = str(marker["id"])
        done = old_markers.get(key, {})
        old_source = done.get("source")  # absent: a file not made by this script, all kept
        entry, source = {}, {}
        for field in ("title", "desc"):
            english = marker.get(field, "")
            text = done.get(field) or ""
            untranslated = old_source is not None and text == old_source.get(field, "")
            if not text or untranslated:
                text = english
            if text:
                entry[field] = text
            if english:
                source[field] = english
        if entry:
            entry["source"] = source
            markers[key] = entry

    write_markers_file(target, args.code, groups, categories, markers, old.get("gamersky"))
    print(f"{target}: {len(groups)} groups, {len(categories)} categories, {len(markers)} markers")
    return 0


if __name__ == "__main__":
    sys.exit(main())
