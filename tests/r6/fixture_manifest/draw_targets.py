#!/usr/bin/env python3
"""MG-659 (R6-004): seeded draw of the brief targets of the frozen main fixture set (standard library, python -I).

The 24 briefs are 8 genres x 3 stacked-constraint levels. Brief number NN = 3 x genre index + level (1-based).
One random.Random(20261203) draws, brief by brief in number order: tempo = randrange(lo, hi + 1), metre =
choice(metres), key = choice(keys), form = choice(forms). Repeated section names get " 1", " 2" suffixes; the length is
the sum of the section bars. stated_in_text follows the level: level 1 states tempo, metre and key; level 2 also the
length; level 3 also the sections.

Usage: draw_targets.py            print the 24 drawn sidecars as one JSON list
       draw_targets.py --write    write tests/fixtures/r6/main/sidecars/main-NN.targets.json
"""
import json
import random
import sys
from pathlib import Path

SEED = 20261203
SCHEMA_ID = "midigenesis.r6.brief_targets.v1"
LEVEL_STATES = {
    1: ("tempo_bpm", "metre", "key"),
    2: ("tempo_bpm", "metre", "key", "length_bars"),
    3: ("tempo_bpm", "metre", "key", "length_bars", "sections"),
}
TARGETS = ("tempo_bpm", "metre", "key", "length_bars", "sections")

# genre, tempo range, metres, keys, forms (section name, bars)
GENRES = [
    ("pop", (96, 124), ["4/4"], ["C major", "G major", "D major", "A minor", "E minor", "F major"], [
        [("Intro", 4), ("Verse", 8), ("Chorus", 8), ("Verse", 8), ("Chorus", 8), ("Outro", 4)],
        [("Verse", 8), ("Prechorus", 4), ("Chorus", 8), ("Verse", 8), ("Prechorus", 4), ("Chorus", 8),
         ("Bridge", 4), ("Chorus", 8)],
        [("Intro", 4), ("Verse", 8), ("Chorus", 8), ("Bridge", 8), ("Chorus", 8)],
    ]),
    ("rock", (110, 150), ["4/4"], ["E minor", "A minor", "D major", "G major", "A mixolydian"], [
        [("Intro", 4), ("Verse", 8), ("Chorus", 8), ("Verse", 8), ("Chorus", 8), ("Solo", 8), ("Chorus", 8)],
        [("Riff", 4), ("Verse", 8), ("Chorus", 8), ("Riff", 4), ("Verse", 8), ("Chorus", 8), ("Outro", 4)],
    ]),
    ("jazz", (88, 176), ["4/4", "3/4"], ["F major", "Bb major", "Eb major", "C minor", "D dorian"], [
        [("Head", 8), ("Head", 8), ("Bridge", 8), ("Head", 8)],
        [("Intro", 4), ("Head", 16), ("Solo", 16), ("Head", 16)],
    ]),
    ("folk", (72, 112), ["3/4", "6/8", "4/4"], ["G major", "D major", "A minor", "E dorian"], [
        [("Verse", 8), ("Verse", 8), ("Refrain", 8), ("Verse", 8), ("Refrain", 8)],
        [("Intro", 2), ("Verse", 8), ("Refrain", 8), ("Verse", 8), ("Refrain", 8), ("Outro", 2)],
    ]),
    ("ambient", (60, 84), ["4/4", "3/4"], ["Eb major", "F lydian", "C# minor", "A major"], [
        [("Drift", 16), ("Bloom", 16), ("Drift", 8)],
        [("Opening", 8), ("Swell", 16), ("Fade", 8)],
    ]),
    ("house", (120, 128), ["4/4"], ["F minor", "A minor", "G minor", "D minor"], [
        [("Intro", 8), ("Build", 8), ("Drop", 16), ("Break", 8), ("Drop", 16), ("Outro", 8)],
        [("Intro", 8), ("Groove", 16), ("Break", 8), ("Groove", 16)],
    ]),
    ("hiphop", (76, 96), ["4/4"], ["C minor", "F# minor", "Bb minor", "D minor"], [
        [("Intro", 4), ("Verse", 16), ("Hook", 8), ("Verse", 16), ("Hook", 8)],
        [("Verse", 8), ("Hook", 8), ("Verse", 8), ("Hook", 8), ("Outro", 4)],
    ]),
    ("chamber", (66, 108), ["3/4", "4/4", "6/8"], ["D minor", "Bb major", "E minor", "A major"], [
        [("Exposition", 8), ("Episode", 8), ("Return", 8), ("Coda", 4)],
        [("Statement", 8), ("Contrast", 8), ("Statement", 8)],
    ]),
]


def number_sections(form):
    """Suffix repeated names with ' 1', ' 2', ... in order; unique names stay as they are."""
    counts = {}
    for name, _ in form:
        counts[name] = counts.get(name, 0) + 1
    seen = {}
    out = []
    for name, bars in form:
        if counts[name] > 1:
            seen[name] = seen.get(name, 0) + 1
            out.append({"name": f"{name} {seen[name]}", "bars": bars})
        else:
            out.append({"name": name, "bars": bars})
    return out


def draw():
    """The 24 sidecar documents in brief-number order."""
    rng = random.Random(SEED)
    docs = []
    for gi, (genre, (lo, hi), metres, keys, forms) in enumerate(GENRES):
        for level in (1, 2, 3):
            num = 3 * gi + level
            tempo = rng.randrange(lo, hi + 1)
            metre = rng.choice(metres)
            key = rng.choice(keys)
            form = rng.choice(forms)
            sections = number_sections(form)
            stated = LEVEL_STATES[level]
            values = {"tempo_bpm": tempo, "metre": metre, "key": key,
                      "length_bars": sum(s["bars"] for s in sections), "sections": sections}
            doc = {"schema": SCHEMA_ID, "brief_id": f"main-{num:02d}"}
            for t in TARGETS:
                doc[t] = {"value": values[t], "stated_in_text": t in stated}
            doc["hints"] = {"genre": genre}
            docs.append(doc)
    return docs


def genre_level(num: int):
    return GENRES[(num - 1) // 3][0], (num - 1) % 3 + 1


def render(doc) -> str:
    return json.dumps(doc, indent=2, ensure_ascii=False) + "\n"


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    docs = draw()
    if argv == ["--write"]:
        out = Path(__file__).resolve().parents[3] / "tests" / "fixtures" / "r6" / "main" / "sidecars"
        out.mkdir(parents=True, exist_ok=True)
        for d in docs:
            (out / f"{d['brief_id']}.targets.json").write_bytes(render(d).encode("utf-8"))
        print(f"wrote {len(docs)} sidecars to {out}")
        return 0
    if argv:
        print("usage: draw_targets.py [--write]", file=sys.stderr)
        return 2
    print(json.dumps(docs, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
