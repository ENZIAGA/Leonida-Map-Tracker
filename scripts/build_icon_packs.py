"""Builds the flat icon packs from scripts/data/icon_glyphs.json: ember_atlas.png, game_atlas.png, dots_atlas.png.

    python scripts/build_icon_packs.py [--chrome <chrome.exe>] [--sheet preview.png]

One glyph per icon, filled, on a 24 x 24 grid ("cut" is taken out of it). Every pack draws the same glyphs on its
own tile, at the places of assets/data/arcade_icons.txt, so all the atlases share one table. A headless Chrome or
Edge draws them. Needs Pillow.
"""

import argparse
import json
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "assets" / "data" / "arcade_icons.txt"
GLYPHS = ROOT / "scripts" / "data" / "icon_glyphs.json"
ICONS = ROOT / "assets" / "icons"
WIDTH, HEIGHT, PLACE = 2112, 1408, 160  # as the other atlases; one place of the table
TILE = 148                              # the tile in its place, the rest is for the shadow
BROWSERS = [r"C:\Program Files\Google\Chrome\Application\chrome.exe",
            r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"]

# family: find (collectibles), story, crime, activity, shop, vehicle
PACKS = {
    # near black, the glyph in the family's colour: the Ember theme
    "ember": {"size": 0.74, "css": "background:#0e0e11;color:{c};border:6px solid color-mix(in srgb,{c} 45%,#0e0e11);border-radius:40px",
              "colours": {"find": "#ffc53d", "story": "#ff7a30", "crime": "#ff6f91", "activity": "#5fd38a", "shop": "#b48cff", "vehicle": "#6cb8ff"}},
    # as the game draws its own places: a pale tile, a black glyph and outline
    "game": {"size": 0.72, "css": "background:{c};color:#16161a;border:9px solid #16161a;border-radius:42px",
             "colours": {"find": "#ffe2a0", "story": "#ffcfae", "crime": "#ffc6d0", "activity": "#bdeacb", "shop": "#dccbff", "vehicle": "#c2dfff"}},
    # round, full colour, a white ring
    "dots": {"size": 0.66, "css": "background:{c};color:#fff;border:9px solid #fff;border-radius:50%",
             "colours": {"find": "#e39400", "story": "#f0561d", "crime": "#dc2f5c", "activity": "#189a55", "shop": "#7a4be8", "vehicle": "#1c7fdb"}},
}


def places():
    """{(icon, family): (x, y)}, from the table of the map categories."""
    found = {}
    for line in TABLE.read_text(encoding="utf-8").splitlines():
        if line and not line.startswith("#"):
            _, _, x, y, _, _, picture = line.split()
            found[tuple(picture.rsplit("-", 1))] = (int(x), int(y))
    return found


def page(pack, glyphs):
    parts = []
    for number, ((icon, family), (x, y)) in enumerate(sorted(places().items())):
        glyph, style = glyphs[icon], pack["css"].format(c=pack["colours"][family])
        shape, mask = glyph["d"], ""
        if "cut" in glyph:
            mask = f'<mask id="m{number}"><rect width="24" height="24" fill="#fff"/><g fill="#000" stroke="#000" stroke-width="0">{glyph["cut"]}</g></mask>'
            shape = f'<g mask="url(#m{number})">{shape}</g>'
        gap, side = (PLACE - TILE) // 2, TILE * pack["size"]
        parts.append(f'<i style="left:{x + gap}px;top:{y + gap}px;{style}"><svg viewBox="0 0 24 24" width="{side}" height="{side}">{mask}{shape}</svg></i>')
    return ("<!doctype html><meta charset=utf-8><style>html,body{margin:0;background:transparent}"
            f"i{{position:absolute;box-sizing:border-box;width:{TILE}px;height:{TILE}px;display:flex;align-items:center;"
            "justify-content:center;box-shadow:0 2px 6px #0007}svg{flex:none;fill:currentColor;stroke:currentColor;stroke-width:0}</style>"
            + "".join(parts))


def main():
    parser = argparse.ArgumentParser(description="Builds the flat icon packs.")
    parser.add_argument("--chrome", default=next((b for b in BROWSERS if Path(b).exists()), "chrome"))
    parser.add_argument("--sheet", type=Path, help="also save a preview of the packs, one above the other")
    args = parser.parse_args()
    glyphs = json.loads(GLYPHS.read_text(encoding="utf-8"))
    atlases = []
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        for name, pack in PACKS.items():
            source, shot = Path(folder) / f"{name}.html", Path(folder) / f"{name}.png"
            source.write_text(page(pack, glyphs), encoding="utf-8")
            subprocess.run([args.chrome, "--headless=new", "--disable-gpu", "--hide-scrollbars", f"--user-data-dir={folder}/profile",
                            "--default-background-color=00000000", f"--window-size={WIDTH},{HEIGHT}", f"--screenshot={shot}",
                            source.as_uri()], check=True, capture_output=True, timeout=60)
            atlas = Image.open(shot).convert("RGBA")
            assert atlas.size == (WIDTH, HEIGHT) and atlas.getpixel((1, 1))[3] == 0, f"{name}: {atlas.size}"
            atlas = atlas.quantize(256, Image.Quantize.FASTOCTREE)  # flat colours: a fifth of the size
            atlas.save(ICONS / f"{name}_atlas.png", optimize=True)
            atlas = atlas.convert("RGBA")
            atlases.append(atlas)
    if args.sheet:
        sheet = Image.new("RGBA", (WIDTH, HEIGHT * len(atlases)), (143, 157, 179, 255))
        for i, atlas in enumerate(atlases):
            sheet.alpha_composite(atlas, (0, i * HEIGHT))
        sheet.convert("RGB").save(args.sheet)


if __name__ == "__main__":
    main()
