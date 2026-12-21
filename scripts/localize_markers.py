"""Writes markers.<code>.json, the marker texts of a language, from mapgenie.json: the hand-made texts of
marker_labels.py (groups, categories, headings, colours) and a local Argos (OPUS-MT) model for the
sentences of the descriptions. The same method as localize_mapgenie_fr.py, for es, pt-BR, it and pl.

    python scripts/localize_markers.py es <extracted Argos en->es package> [--data assets/data]

Needs ctranslate2, and sentencepiece for a package with sentencepiece.model; a package with bpe.model
(OPUS-MT, subword-nmt codes) is read by bpe_tokenizer.py. Machine translation, to be proofread.
"""

import argparse
import json
import re
import sys
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parent))
from marker_labels import LANGUAGES  # noqa: E402
from split_marker_texts import write_markers_file  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MARKDOWN_LINK = re.compile(r"\[([^\]\n]+)\]\(https?://[^)\s]+\)")
HEADING = re.compile(r"^\*\*([^*\n:]+:?)\*\*\s*:?\s*")
ROUTE = re.compile(r"^(\d+)\s*-\s*(.+?)\s+to\s+(.+)$")


def description_lines(text):
    for line in text.splitlines():
        line = MARKDOWN_LINK.sub(r"\1", line.strip())
        bullet = "- " if line.startswith("- ") else ""
        if bullet:
            line = line[2:]
        match = HEADING.match(line)
        heading = match[1].rstrip(":") if match else ""
        body = line[match.end():] if match else line
        yield bullet, heading, body.replace("**", "").strip()


def localized_title(title, is_card, t):
    left, sep, suffix = title.rpartition(" - ")
    if is_card and sep and suffix in t["COLORS"]:
        return f"{left} – {t['COLORS'][suffix]}"
    if title in t["LABELS"]:
        return t["LABELS"][title]
    numbered = t["LABELS"] | t["EXTRA_NUMBERED"]
    for label in sorted(numbered, key=len, reverse=True):
        if title.startswith(label) and re.match(r" \d", title[len(label):]):
            return numbered[label] + title[len(label):]
    return title


class Engine:
    def __init__(self, package):
        import ctranslate2
        self.translator = ctranslate2.Translator(str(package / "model"), compute_type="int8",
                                                 inter_threads=2, intra_threads=4)
        if (package / "sentencepiece.model").exists():
            import sentencepiece
            sp = sentencepiece.SentencePieceProcessor(model_file=str(package / "sentencepiece.model"))
            self.encode = lambda batch: sp.encode(batch, out_type=str)
            self.decode = lambda tokens: sp.decode(tokens).replace("▁", " ")
        else:
            from bpe_tokenizer import BpeTokenizer
            bpe = BpeTokenizer(package / "bpe.model")
            self.encode = lambda batch: [bpe.encode(text) for text in batch]
            self.decode = bpe.decode

    def translate(self, texts, log):
        out = {}
        texts = sorted(texts, key=lambda text: (len(text), text))
        for start in range(0, len(texts), 192):
            batch = texts[start:start + 192]
            encoded = self.encode(batch)
            results = self.translator.translate_batch(
                encoded, beam_size=3, max_batch_size=32, replace_unknowns=True,
                max_decoding_length=min(640, max(map(len, encoded)) * 3 + 16))
            for original, result in zip(batch, results, strict=True):
                text = re.sub(r"[ \t]+", " ", self.decode(result.hypotheses[0])).strip()
                out[original] = text if text and "<unk>" not in text else original
            log(f"{start + len(batch)}/{len(texts)} text segments")
        # The models sometimes loop ("Van Van Van Van"): those again with repeats held back, else English
        looping = [o for o, text in out.items() if loops(text) and not loops(o)]
        if looping:
            encoded = self.encode(looping)
            results = self.translator.translate_batch(
                encoded, beam_size=4, max_batch_size=32, replace_unknowns=True, no_repeat_ngram_size=3,
                repetition_penalty=1.3, max_decoding_length=min(640, max(map(len, encoded)) * 3 + 16))
            kept = 0
            for original, result in zip(looping, results, strict=True):
                text = re.sub(r"[ \t]+", " ", self.decode(result.hypotheses[0])).strip()
                if text and "<unk>" not in text and not loops(text):
                    out[original] = text
                    kept += 1
                else:
                    out[original] = original
            log(f"{len(looping)} looping segments: {kept} translated again, {len(looping) - kept} left in English")
        return out


def loops(text):
    """A word or a few, said three times in a row, or a text far longer than it should be."""
    return re.search(r"\b(\w+(?:\s+\w+){0,3})(?:[\s,]+\1\b){2,}", text, flags=re.IGNORECASE) is not None


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("code", choices=sorted(LANGUAGES))
    parser.add_argument("package", type=Path, help="extracted Argos package (holds model/)")
    parser.add_argument("--data", type=Path, default=ROOT / "assets" / "data")
    args = parser.parse_args(argv)
    t = LANGUAGES[args.code]
    data = json.loads((args.data / "mapgenie.json").read_text(encoding="utf-8-sig"))
    card_categories = {c["id"] for g in data["groups"] if g["name"] == "Collectible Cards" for c in g["categories"]}

    descriptions = {m["desc"]: list(description_lines(m["desc"])) for m in data["markers"] if m["desc"].strip()}
    inputs = set()
    for lines in descriptions.values():
        route = bool(lines and lines[0][1].lower() == "route")
        for _, heading, body in lines:
            if heading and heading.lower() not in t["HEADINGS"]:
                inputs.add(heading)
            if not route and body and any(c.isalpha() for c in body) and body not in t["TERMS"]:
                inputs.add(body)
    translations = dict(t["TERMS"])
    translations.update(Engine(args.package).translate(inputs, lambda s: print(s, flush=True)))

    groups, categories, markers = {}, {}, {}
    for group in data["groups"]:
        if group["name"] in t["LABELS"]:
            groups[group["name"]] = t["LABELS"][group["name"]]
        for category in group["categories"]:
            if category["name"] in t["LABELS"]:
                categories[category["name"]] = t["LABELS"][category["name"]]
    for category in data.get("categories", []):
        if category["name"] in t["LABELS"]:
            categories[category["name"]] = t["LABELS"][category["name"]]
    colon = t["COLON"]
    for marker in data["markers"]:
        entry = {}
        title = localized_title(marker["title"], marker["catId"] in card_categories, t)
        if title != marker["title"]:
            entry["title"] = title
        if marker["desc"] in descriptions:
            out = []
            lines = descriptions[marker["desc"]]
            route = bool(lines and lines[0][1].lower() == "route")
            for bullet, heading, body in lines:
                label = t["HEADINGS"].get(heading.lower(), translations.get(heading, heading))
                if route:
                    match = ROUTE.fullmatch(body)
                    text = t["ROUTE"].format(n=match[1], a=match[2], b=match[3]) if match else body
                else:
                    text = translations.get(body, body)
                out.append(bullet + (f"{label}{colon}" if label else "") + (" " if label and text else "") + text)
            desc = "\n".join(out).strip()
            if desc != marker["desc"]:
                entry["desc"] = desc
        if entry:
            markers[str(marker["id"])] = entry
    target = args.data / f"markers.{args.code}.json"
    write_markers_file(target, args.code, groups, categories, markers)
    print(f"{target.name}: {len(groups)} groups, {len(categories)} categories, {len(markers)} markers")


if __name__ == "__main__":
    main()
