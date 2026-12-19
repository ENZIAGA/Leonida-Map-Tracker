"""Builds the Arcade icon atlas and its table from scripts/data/arcade_icons.txt.

Each icon is drawn on a 16 x 16 grid (14 x 14 for the object, then a dark outline), over a plate of its family's
colour: 20 x 20 cells. The table gives, per map category, its place in the atlas. The other two icon styles
(neon_atlas.png, stickers_atlas.png, made by docs/icones-arcade/rendre.sh) share that table and layout;
ember_atlas.png, game_atlas.png and dots_atlas.png are made by build_icon_packs.py.

With --png <folder>, also writes one picture per icon and family (<style>/<icon>-<family>.png), and the
"collected" check alone (collected.png), to be drawn over any of them: for a renderer that cannot cut pieces
out of an atlas.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "scripts" / "data" / "arcade_icons.txt"
STYLES = ("arcade", "neon", "stickers")
ATLAS = ROOT / "assets" / "icons" / "arcade_atlas.png"
TABLE = ROOT / "assets" / "data" / "arcade_icons.txt"

INK = "#1B1430"
OBJECT = 14   # largest object, in cells
CELLS = 20    # whole icon
PX = 8        # pixels per cell in the atlas
GAP = 16      # between icons, so that shrinking one never takes colour from its neighbour
COLUMNS = 12
COLOR = re.compile(r"#[0-9A-F]{6}\Z")


class SourceError(ValueError):
    pass


def parse(text):
    """Returns (icons, families, maps): {name: (rows, palette)}, {name: colour}, {(source, id): (icon, family)}."""
    palette, families, icons, maps = {}, {}, {}, {}
    current = None
    for number, line in enumerate(text.splitlines(), 1):
        def fail(why):
            raise SourceError(f"line {number}: {why}")
        line = line.rstrip()
        if current is not None:
            if line:
                rows, own = icons[current]
                if len(line) > OBJECT or len(rows) >= OBJECT:
                    fail(f"icon {current} is larger than {OBJECT} x {OBJECT}")
                if rows and len(line) != len(rows[0]):
                    fail(f"icon {current} has rows of different lengths")
                unknown = set(line) - set(own) - {"."}
                if unknown:
                    fail(f"icon {current} uses unknown colours: {''.join(sorted(unknown))}")
                rows.append(line)
                continue
            if not icons[current][0]:
                fail(f"icon {current} is empty")
            current = None
        if not line or line.startswith("#"):
            continue
        words = line.split()
        kind, args = words[0], words[1:]
        if kind in ("color", "family") and len(args) == 2:
            if not COLOR.match(args[1]):
                fail(f"bad colour {args[1]}")
            target = palette if kind == "color" else families
            if args[0] in target:
                fail(f"{kind} {args[0]} given twice")
            target[args[0]] = args[1]
        elif kind == "icon" and args:
            if args[0] in icons:
                fail(f"icon {args[0]} given twice")
            own = dict(palette)
            for change in args[1:]:
                letter, _, colour = change.partition("=")
                if len(letter) != 1 or not COLOR.match(colour):
                    fail(f"bad colour change {change}")
                own[letter] = colour
            current = args[0]
            icons[current] = ([], own)
        elif kind == "map" and len(args) == 4:
            source, category, icon, family = args
            if source not in ("mg", "gs") or not category.isdigit():
                fail(f"bad category {source} {category}")
            if icon not in icons:
                fail(f"unknown icon {icon}")
            if family not in families:
                fail(f"unknown family {family}")
            key = (source, int(category))
            if key in maps:
                fail(f"category {source} {category} given twice")
            maps[key] = (icon, family)
        else:
            fail(f"not understood: {line}")
    return icons, families, maps


def cells(rows, palette, family):
    """{(x, y): colour} of a whole icon on the CELLS x CELLS grid."""
    left = (CELLS - len(rows[0])) // 2
    top = (CELLS - len(rows)) // 2
    grid = {(x + left, y + top): palette[c]
            for y, row in enumerate(rows) for x, c in enumerate(row) if c != "."}
    around = {(x + dx, y + dy) for x, y in grid for dx, dy in ((0, 1), (1, 0), (0, -1), (-1, 0))}
    for spot in around - set(grid):
        grid[spot] = INK
    for y in range(CELLS):
        for x in range(CELLS):
            across, down = min(x, CELLS - 1 - x), min(y, CELLS - 1 - y)
            if across + down >= 2:  # corners cut
                edge = across == 0 or down == 0 or across + down == 2
                grid.setdefault((x, y), INK if edge else family)
    return grid


def layout(maps):
    """Place of each (icon, family) pair in use, in pixels."""
    size = CELLS * PX + GAP
    return {pair: (i % COLUMNS * size + GAP // 2, i // COLUMNS * size + GAP // 2)
            for i, pair in enumerate(sorted(set(maps.values())))}


def table(maps):
    places = layout(maps)
    lines = ["# Place of each map category's icon in icons/arcade_atlas.png. Made by scripts/build_arcade_icons.py.",
             "# <mg|gs> <category id> <x> <y> <width> <height> <picture>; a category not listed keeps its source's icon."]
    for (source, category), pair in sorted(maps.items()):
        x, y = places[pair]
        lines.append(f"{source} {category} {x} {y} {CELLS * PX} {CELLS * PX} {'-'.join(pair)}")
    return "\n".join(lines) + "\n"


def atlas(icons, families, maps):
    from PIL import Image, ImageDraw
    places = layout(maps)
    size = CELLS * PX + GAP
    image = Image.new("RGBA", (COLUMNS * size, -(-len(places) // COLUMNS) * size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for (icon, family), (x0, y0) in places.items():
        for (x, y), colour in cells(*icons[icon], families[family]).items():
            draw.rectangle((x0 + x * PX, y0 + y * PX, x0 + x * PX + PX - 1, y0 + y * PX + PX - 1), fill=colour)
    return image


def collected_badge():
    """The check of PinSprites::drawBadge for a pin of radius 11, alone on a picture the size of an icon."""
    from PIL import Image, ImageDraw
    size, smooth = CELLS * PX, 4
    half = 11 + 1.6 + 0.65           # drawBody: half the room of an icon
    scale = size * smooth / (2 * half)
    image = Image.new("RGBA", (size * smooth, size * smooth), (0x28, 0xD1, 0x7C, 0))
    draw = ImageDraw.Draw(image)
    # The badge would reach past the corner of the icon: kept inside the picture
    radius = 4.4
    cx, cy = half - radius, radius - half
    spot = lambda x, y: ((x + half) * scale, (y + half) * scale)
    draw.ellipse((*spot(cx - radius, cy - radius), *spot(cx + radius, cy + radius)), fill="#28D17C")
    draw.line([spot(cx - 2.0, cy), spot(cx - 0.3, cy + 1.7), spot(cx + 2.3, cy - 1.7)],
              fill="#FFFFFF", width=round(1.4 * scale), joint="curve")
    return image.resize((size, size), Image.LANCZOS)


def write_pictures(folder, maps):
    """One PNG per style and (icon, family) in use, and the check. Returns how many icons were written per style."""
    from PIL import Image
    size = CELLS * PX
    places = layout(maps)
    for style in STYLES:
        (folder / style).mkdir(parents=True, exist_ok=True)
        with Image.open(ATLAS.with_name(f"{style}_atlas.png")) as whole:
            for pair, (x, y) in places.items():
                whole.crop((x, y, x + size, y + size)).save(folder / style / f"{'-'.join(pair)}.png", optimize=True)
    collected_badge().save(folder / "collected.png", optimize=True)
    return len(places)


def main():
    options = argparse.ArgumentParser(description="Builds the Arcade icon atlas and its table.")
    options.add_argument("--png", type=Path, metavar="FOLDER", help="also write one picture per icon there")
    args = options.parse_args()
    try:
        icons, families, maps = parse(SOURCE.read_text(encoding="utf-8"))
    except SourceError as error:
        print(f"{SOURCE.name}, {error}", file=sys.stderr)
        return 1
    atlas(icons, families, maps).save(ATLAS, optimize=True)
    TABLE.write_text(table(maps), encoding="utf-8", newline="\n")
    print(f"{len(icons)} icons, {len(set(maps.values()))} pictures, {len(maps)} categories")
    if args.png:
        print(f"{write_pictures(args.png, maps)} pictures per style and collected.png in {args.png}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
