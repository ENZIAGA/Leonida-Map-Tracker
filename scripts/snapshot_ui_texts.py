"""Snapshot of the texts shown by version 1.4, used by the tests to prove that moving the texts to
language files changed nothing on screen.

Reads the sources and data of the git tag v1.4 (never the working tree) and writes:
  native-overlay/tests/data/ui_texts_1.4.tsv       one "en<TAB>zh<TAB>fr" line per interface text
  native-overlay/tests/data/marker_texts_1.4.json  the French names, titles and descriptions of MapGenie
"""

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TAG = "v1.4"
OUT_DIR = ROOT / "native-overlay" / "tests" / "data"

# One C string literal, wide or narrow; adjacent literals are joined later.
LITERAL = r'L?"(?:[^"\\]|\\.)*"'
LITERALS = rf'(?:{LITERAL}\s*)+'
CALL = re.compile(
    rf'\b(?:tr\s*\(\s*st\s*,|uiText\s*\(\s*[A-Za-z_][\w.()]*\s*,)\s*({LITERALS}),\s*({LITERALS}),\s*({LITERALS})\)')
ARRAY = re.compile(rf'const wchar_t\*\s*(kQuick\w+)\s*\[5\]\s*=\s*\{{\s*((?:{LITERAL}\s*,?\s*)+)\}}')
SYNC_FMT = re.compile(rf'fmt\s*=\s*({LITERAL})')


def git_show(path):
    return subprocess.run(["git", "show", f"{TAG}:{path}"], cwd=ROOT, check=True,
                          capture_output=True).stdout.decode("utf-8")


def decode(literals):
    """Joins adjacent C literals and decodes their escapes."""
    out = []
    for lit in re.findall(LITERAL, literals):
        body = lit[lit.index('"') + 1:-1]
        out.append(body.encode("utf-8").decode("unicode_escape").encode("latin-1").decode("utf-8"))
    return "".join(out)


def escape(text):
    return text.replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n")


def ui_texts():
    files = subprocess.run(["git", "ls-tree", "--name-only", TAG, "native-overlay/src/"], cwd=ROOT,
                           check=True, capture_output=True, text=True).stdout.split()
    triples = set()
    for path in files:
        if not path.endswith(".cpp") or path.endswith("config.cpp"):  # config.cpp: .ini values, not shown
            continue
        source = git_show(path)
        for match in CALL.finditer(source):
            triples.add(tuple(decode(g) for g in match.groups()))
        arrays = {name: re.findall(LITERAL, body) for name, body in ARRAY.findall(source)}
        if "kQuickTagsEn" in arrays and "kQuickTagsFrFromEn" in arrays:
            for en, fr in zip(arrays["kQuickTagsEn"], arrays["kQuickTagsFrFromEn"]):
                triples.add((decode(en), decode(en), decode(fr)))
        if "kQuickTagsZh" in arrays and "kQuickTagsFrFromZh" in arrays:
            for zh, fr in zip(arrays["kQuickTagsZh"], arrays["kQuickTagsFrFromZh"]):
                triples.add((decode(zh), decode(zh), decode(fr)))
        # Local three-language arrays indexed at run time (the tracker corner names)
        for en_body, zh_body, fr_body in re.findall(
                rf'const wchar_t\*\s*en\[\]\s*=\s*\{{([^}}]*)\}};\s*const wchar_t\*\s*zh\[\]\s*=\s*\{{([^}}]*)\}};'
                rf'\s*const wchar_t\*\s*fr\[\]\s*=\s*\{{([^}}]*)\}};', source):
            for en, zh, fr in zip(*(re.findall(LITERAL, b) for b in (en_body, zh_body, fr_body))):
                triples.add((decode(en), decode(zh), decode(fr)))
        if path.endswith("overlay_window.cpp"):
            # The sync toast: English default, then the French and Chinese variants, in this order
            formats = [decode(m) for m in SYNC_FMT.findall(source)]
            if len(formats) == 3:
                triples.add((formats[0], formats[2], formats[1]))
    return sorted(triples)


def marker_texts():
    data = json.loads(git_show("assets/data/mapgenie.json"))
    out = {"groups": {}, "categories": {}, "markers": {}}
    for group in data.get("groups", []):
        if group.get("nameFr"):
            out["groups"][group["name"]] = group["nameFr"]
        for category in group.get("categories", []):
            if category.get("nameFr"):
                out["categories"][category["name"]] = category["nameFr"]
    for category in data.get("categories", []):
        if category.get("nameFr"):
            out["categories"][category["name"]] = category["nameFr"]
    for marker in data.get("markers", []):
        entry = {}
        if marker.get("titleFr"):
            entry["title"] = marker["titleFr"]
        if marker.get("descFr"):
            entry["desc"] = marker["descFr"]
        if entry:
            out["markers"][str(marker["id"])] = entry
    return out


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    triples = ui_texts()
    with open(OUT_DIR / "ui_texts_1.4.tsv", "w", encoding="utf-8", newline="\n") as f:
        f.write("# Interface texts of version 1.4 (en, zh, fr), from scripts/snapshot_ui_texts.py\n")
        for triple in triples:
            f.write("\t".join(escape(t) for t in triple) + "\n")
    markers = marker_texts()
    with open(OUT_DIR / "marker_texts_1.4.json", "w", encoding="utf-8", newline="\n") as f:
        json.dump(markers, f, ensure_ascii=False, indent=1, sort_keys=True)
        f.write("\n")
    titles = sum(1 for m in markers["markers"].values() if "title" in m)
    descs = sum(1 for m in markers["markers"].values() if "desc" in m)
    names = len(markers["groups"]) + len(markers["categories"])
    print(f"ui texts={len(triples)} titles={titles} descs={descs} names={names}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
