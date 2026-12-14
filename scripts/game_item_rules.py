"""Matching rules between the game's collectible ids and MapGenie markers.

Shared by build_game_item_map.py (which builds data/game_items.txt) and the import scripts.
Each rule was checked in game against markers already marked by hand:
  - collectible cards: same person name, colour matched on its last word
  - unique weapon variants: marker title starts with the game name
  - cocaine flamingos: "Cocaine Flamingo N" is the N-th flamingo id, in id-name order
  - book swaps: "Book Swap N" is collectiblelibrarybook00N
  - illegal operations: same name as the marker
  - Kenton's treasures: the game numbers them 1-30 without names, so they only count as a
    block: once all 30 are found, the 30 treasures listed by the five Spanish wrecks and
    those five wreck markers are marked together
"""

import collections
import re
import unicodedata

CARD_ALIASES = {"rightwing": "right wing", "junior taufua": "tusi taufua"}
# Treasure names as written in the wreck descriptions -> title of the treasure marker.
TREASURE_ALIASES = {"cermonial knife": "ceremonial knife", "santa eulalia bell": "sierra santa bell"}
KENTON_SET = "kenton_wrecks"


def kenton_block(table, mapgenie):
    """Return (hashes of "Kenton's Treasure #N", markers of the wrecks listing treasures and of those treasures)."""
    categories = {c["id"]: c["name"] for g in mapgenie["groups"] for c in g["categories"]}
    hashes = [h for h, name in table if re.fullmatch(r"Kenton's Treasure #\d+", name)]
    treasures = collections.defaultdict(list)
    for marker in mapgenie["markers"]:
        if categories[marker["catId"]] == "Kenton's Treasure":
            treasures[norm(marker["title"])].append(marker)
    markers, listed = [], 0
    for wreck in mapgenie["markers"]:
        if categories[wreck["catId"]] != "Shipwreck":
            continue
        names = re.findall(r"^- (.+)$", wreck["desc"], re.M)
        if not names:
            continue
        markers.append(wreck)
        for name in names:
            listed += 1
            key = norm(name)
            hits = treasures.get(TREASURE_ALIASES.get(key, key), [])
            if len(hits) != 1:
                return hashes, []
            markers.append(hits[0])
    return hashes, markers if listed == len(hashes) else []


def norm(text):
    text = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]+", " ", text).strip()


def build_matches(table, found, mapgenie):
    categories = {c["id"]: (g["name"], c["name"]) for g in mapgenie["groups"] for c in g["categories"]}
    names = collections.defaultdict(list)
    for item_hash, name in table:
        names[item_hash].append(name)

    def markers_of(category_name):
        return [m for m in mapgenie["markers"] if categories[m["catId"]][1] == category_name]

    cards = collections.defaultdict(list)
    for marker in mapgenie["markers"]:
        if categories[marker["catId"]][0] == "Collectible Cards":
            person, _, variant = marker["title"].rpartition(" - ")
            cards[norm(person)].append((variant, marker))
    weapons = markers_of("Unique Weapon Variant")
    flamingo_order = [name for _hash, name in table if name.startswith("pinkflamingoslocation")]
    flamingos = {m["title"]: m for m in markers_of("Cocaine Flamingo")}
    books = {m["title"]: m for m in markers_of("Book Swap")}
    operations = collections.defaultdict(list)
    for marker in mapgenie["markers"]:
        if categories[marker["catId"]][0] == "Illegal Operations":
            operations[norm(marker["title"])].append(marker)

    matched, unmatched = [], []
    for item_hash, category in found.items():
        name = (names.get(item_hash) or [None])[0]
        if name is None:
            unmatched.append((category, hex(item_hash)))
            continue
        marker = None
        if category == "gang_operations":
            hits = operations.get(norm(name), [])
            marker = hits[0] if len(hits) == 1 else None
        elif category == "weapons":
            key = norm(name)
            hits = [m for m in weapons if norm(m["title"]) == key or norm(m["title"]).startswith(key + " ")]
            marker = hits[0] if len(hits) == 1 else None
        elif name.startswith("pinkflamingoslocation"):
            title = "Cocaine Flamingo %02d" % (flamingo_order.index(name) + 1)
            marker = flamingos.get(title)
        elif re.fullmatch(r"collectiblelibrarybook\d+", name):
            marker = books.get("Book Swap %d" % int(name[-3:]))
        elif category == "collectibles" and not re.search(r"\d+[a-d]?$", name):
            person, variant = re.fullmatch(r"(.*?)(?: \(([^)]+)\))?", name).groups()
            key = norm(person)
            candidates = cards.get(key) or cards.get(CARD_ALIASES.get(key, ""), [])
            wanted = norm(variant) if variant else "standard"
            hits = [m for v, m in candidates if (norm(v).split() or ["standard"])[-1] == wanted]
            if not hits and not variant and len(candidates) == 1:
                hits = [candidates[0][1]]
            marker = hits[0] if len(hits) == 1 else None
        if marker:
            matched.append((name, marker, categories[marker["catId"]]))
        else:
            unmatched.append((category, name))
    return matched, unmatched


def joaat(text):
    """The game's name hash (Jenkins one-at-a-time, lower-cased)."""
    h = 0
    for c in text.lower().encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


def load_item_table(path):
    """data/game_items.txt -> ({hash: (kind, key or set/pool name)}, {set: [keys]}, {set: [member hashes]})."""
    from pathlib import Path
    items, sets, set_members = {}, collections.defaultdict(list), collections.defaultdict(list)
    for line in Path(path).read_text(encoding="ascii").splitlines():
        parts = line.split()
        if len(parts) != 3 or parts[0].startswith("#"):
            continue
        if parts[0] == "=":
            sets[parts[1]].append(parts[2])
        elif parts[0] != "@":
            items[int(parts[0], 16)] = (parts[1], parts[2])
            if parts[1] == "s":
                set_members[parts[2]].append(int(parts[0], 16))
    return items, sets, set_members
