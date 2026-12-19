"""python -m unittest discover -s scripts/tests"""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import make_marker_template  # noqa: E402

DATASET = {
    "source": "mapgenie",
    "groups": [{"id": 1, "name": "Exploration", "categories": [{"id": 10, "name": "Watch"}]}],
    "markers": [
        {"id": 5, "catId": 10, "title": "Gold watch", "desc": "On the table"},
        {"id": 6, "catId": 10, "title": "Silver watch", "desc": ""},
    ],
}


class MakeTemplateTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = Path(self.tmp.name)
        (self.dir / "mapgenie.json").write_text(json.dumps(DATASET), encoding="utf-8")

    def tearDown(self):
        self.tmp.cleanup()

    def read(self, code):
        return json.loads((self.dir / f"markers.{code}.json").read_text(encoding="utf-8"))

    def test_new_language_is_prefilled_in_english(self):
        self.assertEqual(make_marker_template.main(["es", "--data", str(self.dir)]), 0)
        data = self.read("es")
        self.assertEqual(data["language"], "es")
        self.assertEqual(data["groups"], {"Exploration": "Exploration"})
        self.assertEqual(data["categories"], {"Watch": "Watch"})
        self.assertEqual(data["markers"]["5"], {"title": "Gold watch", "desc": "On the table",
                                                "source": {"title": "Gold watch", "desc": "On the table"}})
        self.assertEqual(data["markers"]["6"], {"title": "Silver watch", "source": {"title": "Silver watch"}})

    def test_existing_translations_are_kept(self):
        (self.dir / "markers.es.json").write_text(json.dumps({
            "language": "es", "categories": {"Watch": "Reloj"},
            "markers": {"5": {"title": "Reloj de oro"}, "999": {"title": "gone"}},
            "gamersky": {"markers": {"900": {"title": "Huevo"}}}}), encoding="utf-8")
        self.assertEqual(make_marker_template.main(["es", "--data", str(self.dir)]), 0)
        data = self.read("es")
        self.assertEqual(data["categories"], {"Watch": "Reloj"})
        self.assertEqual(data["markers"]["5"]["title"], "Reloj de oro")
        self.assertEqual(data["markers"]["5"]["desc"], "On the table")
        self.assertNotIn("999", data["markers"])  # marker no longer in the data
        self.assertEqual(data["gamersky"], {"markers": {"900": {"title": "Huevo"}}})

    def test_untranslated_copy_follows_new_english(self):
        # A text still equal to its English source was never translated: a new English replaces it
        (self.dir / "markers.es.json").write_text(json.dumps({"language": "es", "markers": {
            "5": {"title": "Old gold watch", "desc": "Mesa", "source": {"title": "Old gold watch", "desc": "On the table"}}}}),
            encoding="utf-8")
        self.assertEqual(make_marker_template.main(["es", "--data", str(self.dir)]), 0)
        entry = self.read("es")["markers"]["5"]
        self.assertEqual(entry["title"], "Gold watch")      # English changed, was untranslated
        self.assertEqual(entry["desc"], "Mesa")             # translated: kept
        self.assertEqual(entry["source"], {"title": "Gold watch", "desc": "On the table"})


if __name__ == "__main__":
    unittest.main()
