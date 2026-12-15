"""The activities of the table use exactly the statistics the game answered in the research probe."""
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from game_item_rules import activity_lines, joaat  # noqa: E402


class ActivityLines(unittest.TestCase):
    def setUp(self):
        mapgenie = json.loads((ROOT / "assets/data/mapgenie.json").read_text(encoding="utf-8"))
        self.lines = [line.split() for line in activity_lines(mapgenie)]
        self.probe = {"act.drone_route": set(), "act.range": set(), "act.challenge": set()}
        for line in (ROOT / "assets/data/stat_probe.txt").read_text(encoding="utf-8").splitlines():
            parts = line.split()
            family = ".".join(parts[0].split(".")[:2])
            if family in self.probe:
                self.probe[family].add(tuple(int(p, 16) for p in parts[3:5]))

    def of(self, kind):
        return [p for p in self.lines if p[1] == kind]

    def test_same_statistics_as_the_probe(self):
        pairs = lambda kind: {(int(p[4], 16), int(p[3], 16)) for p in self.of(kind)}
        self.assertEqual(pairs("d"), self.probe["act.drone_route"])
        self.assertEqual(pairs("a"), self.probe["act.range"])
        self.assertEqual({int(p[0], 16) for p in self.of("h")}, {p[0] for p in self.probe["act.challenge"]})

    def test_one_marker_each(self):
        keys = [p[2] for p in self.lines if p[1] in "dh" or p[0] == "="]
        self.assertEqual((len(keys), len(set(keys))), (42 + 13 + 12, 42 + 13 + 12))

    def test_seen_in_game(self):
        route = next(p for p in self.of("d") if p[2] == "mg:1091790")
        self.assertEqual((int(route[3], 16), int(route[4], 16)), (joaat("draperisland"), joaat("routea")))


if __name__ == "__main__":
    unittest.main()
