"""subword-nmt BPE (codes version 0.2) with a light Moses-like tokenizer, for OPUS-MT models packaged by Argos."""
import re


class BpeTokenizer:
    def __init__(self, codes_path):
        self.ranks = {}
        with open(codes_path, encoding="utf-8") as f:
            for i, line in enumerate(f):
                if i == 0 and line.startswith("#version"):
                    continue
                parts = line.rstrip("\n").split(" ")
                if len(parts) == 2 and tuple(parts) not in self.ranks:
                    self.ranks[tuple(parts)] = len(self.ranks)
        self.cache = {}

    def _word(self, w):
        if w in self.cache:
            return self.cache[w]
        sym = list(w[:-1]) + [w[-1] + "</w>"]
        while len(sym) > 1:
            pairs = [(self.ranks.get((a, b), 1 << 30), i) for i, (a, b) in enumerate(zip(sym, sym[1:]))]
            r, i = min(pairs)
            if r == 1 << 30:
                break
            a, b = sym[i], sym[i + 1]
            out, j = [], 0
            while j < len(sym):
                if j < len(sym) - 1 and sym[j] == a and sym[j + 1] == b:
                    out.append(a + b)
                    j += 2
                else:
                    out.append(sym[j])
                    j += 1
            sym = out
        if sym[-1] == "</w>":
            sym = sym[:-1]
        elif sym[-1].endswith("</w>"):
            sym[-1] = sym[-1][:-4]
        toks = [s + "@@" for s in sym[:-1]] + [sym[-1]]
        self.cache[w] = toks
        return toks

    @staticmethod
    def tokenize(text):
        text = text.replace("’", "'").replace("“", '"').replace("”", '"')
        # as Moses does for English: "Simon's" is "Simon 's"
        return re.findall(r"\d+(?:[.,]\d+)*|'\w+|\w+|[^\w\s]", text, flags=re.UNICODE)

    def encode(self, text):
        out = []
        for w in self.tokenize(text):
            # Moses escapes these, and the OPUS-MT models learnt them so
            w = w.replace("&", "&amp;").replace("'", "&apos;").replace('"', "&quot;")
            out.extend(self._word(w))
        return out

    @staticmethod
    def decode(tokens):
        s = " ".join(tokens).replace("@@ ", "").replace("@@", "")
        s = s.replace("&apos;", "'").replace("&quot;", '"').replace("&amp;", "&")
        s = re.sub(r" ([.,;:!?%)\]])", r"\1", s)
        s = re.sub(r"([(\[]) ", r"\1", s)
        s = re.sub(r" ' ", "'", s)
        s = re.sub(r'" (.*?) "', r'"\1"', s)
        return s.strip()
