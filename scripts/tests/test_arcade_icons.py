import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import build_arcade_icons as b

HEAD = "color r #FF0000\nfamily find #FFC91F\n"
DOT = "icon dot\nr\n\n"


class Source(unittest.TestCase):
    def refuse(self, text, why):
        with self.assertRaisesRegex(b.SourceError, why):
            b.parse(text)

    def test_good(self):
        icons, families, maps = b.parse(HEAD + DOT + "map mg 1 dot find\n")
        self.assertEqual(icons["dot"][0], ["r"])
        self.assertEqual(maps, {("mg", 1): ("dot", "find")})

    def test_own_colour(self):
        icons, _, _ = b.parse(HEAD + "icon dot r=#00FF00\nr\n")
        self.assertEqual(icons["dot"][1]["r"], "#00FF00")

    def test_refused(self):
        self.refuse(HEAD + "icon big\n" + "r" * 15 + "\n", "larger")
        self.refuse(HEAD + "icon big\n" + "r\n" * 15, "larger")
        self.refuse(HEAD + "icon odd\nrr\nr\n", "different lengths")
        self.refuse(HEAD + "icon odd\nrz\n", "unknown colours: z")
        self.refuse(HEAD + "icon none\n\n", "empty")
        self.refuse(HEAD + DOT + DOT, "twice")
        self.refuse(HEAD + DOT + "map mg 1 cat find\n", "unknown icon")
        self.refuse(HEAD + DOT + "map mg 1 dot sea\n", "unknown family")
        self.refuse(HEAD + DOT + "map mg 1 dot find\n" * 2, "twice")
        self.refuse(HEAD + DOT + "map xx 1 dot find\n", "bad category")

    def test_plate(self):
        grid = b.cells(["r"], {"r": "#FF0000"}, "#FFC91F")
        x, y = next(k for k, v in grid.items() if v == "#FF0000")
        self.assertEqual([grid[(x + i, y)] for i in range(1, 3)], [b.INK, "#FFC91F"])
        self.assertEqual(grid[(b.CELLS - 1, y)], b.INK)   # the edge of the plate
        self.assertNotIn((0, 0), grid)                    # its corners are cut


class Files(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.icons, cls.families, cls.maps = b.parse(b.SOURCE.read_text(encoding="utf-8"))

    def test_every_icon_fits(self):
        for name, (rows, palette) in self.icons.items():
            for x, y in b.cells(rows, palette, "#FFFFFF"):
                self.assertTrue(0 <= x < b.CELLS and 0 <= y < b.CELLS, name)

    def test_every_icon_used(self):
        self.assertEqual(set(self.icons), {icon for icon, _ in self.maps.values()})

    def test_every_category_has_its_icon(self):
        for source, file in (("mg", "mapgenie"), ("gs", "gamersky")):
            data = json.loads((b.ROOT / "assets" / "data" / f"{file}.json").read_text(encoding="utf-8"))
            known = {c["id"] for g in data["groups"] for c in g["categories"]}
            self.assertEqual({i for s, i in self.maps if s == source}, known)   # every one, no other

    def test_one_picture_per_icon(self):
        from PIL import Image, ImageChops
        size = b.CELLS * b.PX
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder) / "new"
            b.write_pictures(folder, self.maps)
            names = {line.split()[6] for line in b.table(self.maps).splitlines() if not line.startswith("#")}
            self.assertEqual({p.name for p in folder.iterdir()}, set(b.STYLES) | {"collected.png"})
            for style in b.STYLES:
                self.assertEqual({p.stem for p in (folder / style).iterdir()}, names)
            whole = b.atlas(self.icons, self.families, self.maps)
            x, y = b.layout(self.maps)[("book", "find")]
            with Image.open(folder / "arcade" / "book-find.png") as book:
                piece = whole.crop((x, y, x + size, y + size))
                self.assertIsNone(ImageChops.difference(book.convert("RGBA"), piece).getbbox(alpha_only=False))
            with Image.open(folder / "collected.png") as check:
                self.assertEqual(check.size, (size, size))
                self.assertEqual(check.getpixel((10, size - 10))[3], 0)   # only the check, nothing else
                self.assertGreater(check.getchannel("A").getextrema()[1], 250)

    def test_styles_share_the_layout(self):
        from PIL import Image
        size = b.CELLS * b.PX
        for style in b.STYLES:
            with Image.open(b.ATLAS.with_name(f"{style}_atlas.png")) as picture:
                alpha = picture.convert("RGBA").getchannel("A")
                inside = Image.new("L", alpha.size, 255)
                for pair, (x, y) in b.layout(self.maps).items():
                    self.assertGreater(alpha.getpixel((x + size // 2, y + size // 2 + 20)) +
                                       alpha.crop((x + 40, y + 40, x + 120, y + 120)).getextrema()[1], 200, (style, pair))
                    inside.paste(0, (x, y, x + size, y + size))
                inside.paste(0, mask=alpha.point(lambda a: 255 if a < 8 else 0))
                self.assertIsNone(inside.getbbox(), style)   # nothing cut off around an icon

    def test_generated_files_up_to_date(self):
        from PIL import Image, ImageChops
        self.assertEqual(b.TABLE.read_text(encoding="utf-8"), b.table(self.maps))
        made = b.atlas(self.icons, self.families, self.maps)
        with Image.open(b.ATLAS) as saved:
            self.assertEqual(saved.size, made.size)
            self.assertIsNone(ImageChops.difference(saved.convert("RGBA"), made).getbbox(alpha_only=False))


if __name__ == "__main__":
    unittest.main()
