#!/usr/bin/env python3
"""Validity fixtures for the Round 6 experiments: constructed, labelled music-theory passages (MG-725, R6-176).

    python -I scripts/experiments/validity.py theory generate --split dev|test --out DIR
    python -I scripts/experiments/validity.py theory write-manifest        (authoring: dev files + manifest)
    python -I scripts/experiments/validity.py theory check [--self-test]   (CTest governance.r6_theory_fixtures_manifest)
    python -I scripts/experiments/validity.py theory check-definitions [--self-test]
                                                                            (CTest governance.r6_theory_definitions_frozen)
    python -I scripts/experiments/validity.py theory write-v2              (authoring: version 2 set, MG-874)
    python -I scripts/experiments/validity.py theory check-v2 [--self-test] (CTest governance.r6_theory_definitions_v2)
    python -I scripts/experiments/validity.py paraphrase write | check-set | check-targets | check-typology [--self-test]
        (MG-713: deterministic brief paraphrases; CTests governance.r6_paraphrase_set|targets|typology)
    python -I scripts/experiments/validity.py critique capture --bin DIR | write | check | test
        (MG-701: frozen critique validation set in tests/r6/critique/validation_set; CTest
        governance.r6_critique_validation_set runs `critique test`)
    python -I scripts/experiments/validity.py robustness run --ws EXE --out REPORT --work DIR [--briefs main-01,..]
        [--mock-briefs main-01] | check-report REPORT | self-test
        (MG-716: brief-perturbation robustness on the plan path; CTests cli.r6_brief_robustness,
        governance.r6_brief_robustness_selftest)

The rules are defined in docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (frozen; its sha256 is in
tests/r6/theory/fixtures/manifest.json) and the fixtures in theory-fixtures.md beside it. How a passage is made:

1. A seeded random stream (RandomStream, the core's xoshiro256**) draws the passage parameters: progression, rhythm,
   the voice pair and the bar and beat of the planted instance.
2. A depth-first search fills a quarter-note grid (one pitch or rest per voice and quarter) so that every step is
   clean, except at the plant, which must show exactly its planted event (or, for a hard negative, its near-miss
   shape with no event).
3. The label is written from the plant (construction), never from a checker.
4. The exhaustive detector (the frozen definitions applied to the plain note list) must find exactly the labelled
   findings; otherwise the draw is rejected and the stream draws again (`rejected_draws`).

Standard library only; offline; deterministic bytes (sorted JSON keys, LF, fixed SMF layout).
"""
import argparse
import hashlib
import json
import math
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import freeze  # noqa: E402,F401  (no Windows error dialogs for this process and its children)
from stats import RandomStream  # noqa: E402

REPO = Path(__file__).resolve().parents[2]
DEFINITIONS = "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md"
FIXTURES = "tests/r6/theory/fixtures"
GENERATOR = "scripts/experiments/validity.py"
PPQ, BAR = 480, 1920
SEED_FAMILY = 20261203
SEED_OFFSET = {"dev": 0, "test": 500000}
RULES = ["vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer", "vl.voice_crossing",
         "vl.spacing_upper", "vl.range", "vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"]
SEVERITY = {"vl.hidden_outer:fifth": "info", "cad.type": "info"}
NAMED_NEAR_MISSES = ["hn.contrary_fifths", "hn.fifths_across_rest", "hn.fifth_to_twelfth_contrary",
                     "hn.static_doubled_octave", "hn.inner_lt_descends", "hn.crossing_one_onset",
                     "hn.spacing_exact_octave"]
PROFILES = {"fixture.upper": (60, 81), "fixture.middle": (53, 74), "fixture.low_middle": (48, 69),
            "fixture.lower": (36, 64), "fixture.compass": (41, 79), "example.open": (0, 127)}
TEXTURES = {
    "two_voice": [("U", "fixture.upper"), ("L", "fixture.lower")],
    "chorale": [("S", "fixture.upper"), ("A", "fixture.middle"), ("T", "fixture.low_middle"), ("B", "fixture.lower")],
    "pop": [("M", "fixture.upper"), ("C1", "fixture.compass"), ("C2", "fixture.compass"), ("C3", "fixture.compass"),
            ("Bs", "fixture.lower")],
}
NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
SCALES = {"major": [0, 2, 4, 5, 7, 9, 11], "minor": [0, 2, 3, 5, 7, 8, 11],  # minor = harmonic minor
          "natural_minor": [0, 2, 3, 5, 7, 8, 10], "dorian": [0, 2, 3, 5, 7, 9, 10], "mixolydian": [0, 2, 4, 5, 7, 9, 10]}
# roman -> (root offset, chord intervals); the minor V is the major dominant of harmonic minor.
ROMANS = {
    "major": {"I": (0, [0, 4, 7]), "ii": (2, [0, 3, 7]), "iii": (4, [0, 3, 7]), "IV": (5, [0, 4, 7]),
              "V": (7, [0, 4, 7]), "vi": (9, [0, 3, 7]), "viio": (11, [0, 3, 6]), "V7": (7, [0, 4, 7, 10]),
              "ii7": (2, [0, 3, 7, 10]), "viih7": (11, [0, 3, 6, 10]), "bVII": (10, [0, 4, 7])},
    "minor": {"i": (0, [0, 3, 7]), "iio": (2, [0, 3, 6]), "III": (3, [0, 4, 7]), "iv": (5, [0, 3, 7]),
              "V": (7, [0, 4, 7]), "VI": (8, [0, 4, 7]), "viio": (11, [0, 3, 6]), "V7": (7, [0, 4, 7, 10]),
              "iih7": (2, [0, 3, 6, 10]), "viio7": (11, [0, 3, 6, 9]), "IV": (5, [0, 4, 7])},
}
TO_MINOR = {"I": "i", "ii": "iio", "iii": "III", "IV": "iv", "vi": "VI", "ii7": "iih7", "viih7": "viio7"}
DOMINANT = {"V", "V7", "viio", "viio7", "viih7"}
SUFFIX = {(0, 4, 7): "", (0, 3, 7): "m", (0, 3, 6): "dim", (0, 4, 7, 10): "7", (0, 3, 7, 10): "m7",
          (0, 3, 6, 10): "m7b5", (0, 3, 6, 9): "dim7"}
KEYS = [(t, m) for t in range(12) for m in ("major", "minor")]
PROGRESSIONS = {"t1": "I IV V I vi ii V I", "t2": "I vi ii V I IV V I", "t3": "I V vi IV I ii V I",
                "t4": "I IV ii V I vi IV V"}


# ---------------------------------------------------------------- small helpers

def sha256(data):
    return hashlib.sha256(data).hexdigest()


def dumps(obj):
    """Canonical JSON bytes: sorted keys, compact separators, final LF."""
    return (json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=True) + "\n").encode("ascii")


def shuffled(rng, items):
    items = list(items)
    for i in range(len(items) - 1, 0, -1):
        j = rng.below(i + 1)
        items[i], items[j] = items[j], items[i]
    return items


def pick(rng, items):
    return items[rng.below(len(items))]


def key_id(key):
    return "k%02d%s" % (key[0], key[1][:3])


def roman_in(roman, mode):
    return TO_MINOR.get(roman, roman) if mode == "minor" else roman


def chord(key, roman, bass="root"):
    """A chord span's content for `roman` in `key`; bass: root, third, fifth."""
    tonic, mode = key
    roman = roman_in(roman, mode)
    off, ivs = ROMANS[mode][roman]
    root = (tonic + off) % 12
    pcs = [(root + i) % 12 for i in ivs]
    bass_pc = {"root": pcs[0], "third": pcs[1], "fifth": pcs[2]}[bass]
    return {"roman": roman, "root_pc": root, "pcs": pcs, "bass_pc": bass_pc,
            "seventh_pc": pcs[3] if len(pcs) == 4 else None, "symbol": NAMES[root] + SUFFIX[tuple(ivs)]
            + ("" if bass == "root" else "/" + NAMES[bass_pc])}


def bar_beat(tick):
    return tick // BAR + 1, (tick % BAR) / PPQ + 1.0


def finding(rule, voices, tracks, tick, subtype=None, evidence=None, source="construction", defs=""):
    bar, beat = bar_beat(tick)
    sev = SEVERITY.get(rule + ":" + str(subtype), SEVERITY.get(rule, "warning"))
    return {"schema": "mg.theory.finding/1", "rule_id": rule, "subtype": subtype, "definitions_sha256": defs,
            "tracks": tracks, "voices": voices, "bar": bar, "beat": beat, "tick": tick, "severity": sev,
            "evidence": evidence or {}, "label_source": source}


def match_key(f):
    """Two findings match on rule, subtype, voices, tick (and, for cad.type, the IAC and none reasons)."""
    ev = f["evidence"]
    return (f["rule_id"], f["subtype"], tuple(f["voices"]), f["tick"],
            (tuple(ev.get("iac_reason", [])), ev.get("none_reason")) if f["rule_id"] == "cad.type" else ())


# ---------------------------------------------------------------- exhaustive detector (theory-definitions.md 2-11)

def sounding(notes, t):
    for n in notes:
        if n["tick"] <= t < n["tick"] + n["dur"]:
            return n
    return None


def covered(notes, t1, t2):
    """True when the voice sounds without a rest over [t1, t2)."""
    t = t1
    while t < t2:
        n = sounding(notes, t)
        if n is None:
            return False
        t = n["tick"] + n["dur"]
    return True


def pair_onsets(a, b):
    ts = sorted({n["tick"] for n in a} | {n["tick"] for n in b})
    return [t for t in ts if sounding(a, t) and sounding(b, t)]


def merged_spans(chords):
    """Consecutive spans with the same roman and pitch classes merged into one (section 2)."""
    out = []
    for c in chords:
        if out and out[-1]["roman"] == c["roman"] and out[-1]["pcs"] == c["pcs"] and \
                out[-1]["tick"] + out[-1]["dur"] == c["tick"]:
            out[-1] = dict(out[-1], dur=out[-1]["dur"] + c["dur"])
        else:
            out.append(dict(c))
    return out


VOCABULARY = {"major": {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"},
              "minor": {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"}}


def known(c, mode):
    return c["roman"] in VOCABULARY[mode]


def resolution(notes, last, tc):
    """The first pitch other than last's with onset in [tc, tc + 480], "rest" when the line ends first, else None."""
    t = tc
    while t <= tc + PPQ:
        x = sounding(notes, t)
        if x is None:
            return "rest"
        if x["pitch"] != last["pitch"]:
            return x["pitch"]
        t = x["tick"] + x["dur"]
    return None


def detect(doc):
    """Every finding of the nine rules in a plain note list (mg.theory.notes/1)."""
    voices = doc["voices"]
    names = [v["name"] for v in voices]
    notes = [v["notes"] for v in voices]
    n = len(voices)
    out = []

    def add(rule, idx, tick, subtype=None, evidence=None):
        out.append(finding(rule, [names[i] for i in idx], list(idx), tick, subtype, evidence, "checker"))

    for i in range(n):
        for j in range(i + 1, n):
            e = pair_onsets(notes[i], notes[j])
            h = {t: sounding(notes[i], t)["pitch"] - sounding(notes[j], t)["pitch"] for t in e}
            for t1, t2 in zip(e, e[1:]):  # pair transitions (D5: a rest breaks them)
                if not (covered(notes[i], t1, t2) and covered(notes[j], t1, t2)):
                    continue
                du = sounding(notes[i], t2)["pitch"] - sounding(notes[i], t1)["pitch"]
                dl = sounding(notes[j], t2)["pitch"] - sounding(notes[j], t1)["pitch"]
                c1, c2 = abs(h[t1]) % 12, abs(h[t2]) % 12
                shift = du % 12 == 0 and dl % 12 == 0  # octave shift: a restatement, not a parallel
                if du * dl > 0 and c1 == c2 == 7 and not shift:
                    add("vl.parallel_fifths", (i, j), t2)
                if du * dl > 0 and c1 == c2 == 0 and not shift:
                    add("vl.parallel_octaves_unisons", (i, j), t2)
                if (i, j) == (0, n - 1) and du * dl > 0 and c2 in (0, 7) and c1 != c2 and abs(du) >= 3 \
                        and abs(dl) >= 3:
                    add("vl.hidden_outer", (i, j), t2, "octave" if c2 == 0 else "fifth")
            if j == i + 1:  # adjacent pairs: crossing runs (D1) and spacing runs (upper pairs only)
                for test, rule, minimum in ((lambda t: h[t] < 0, "vl.voice_crossing", 2),
                                            (lambda t: abs(h[t]) > 12, "vl.spacing_upper", 1)):
                    if rule == "vl.spacing_upper" and j == n - 1:
                        continue
                    run = []
                    for t in e + [None]:
                        if t is not None and test(t):
                            run.append(t)
                            continue
                        if len(run) >= minimum:
                            add(rule, (i, j), run[0], None, {"run": [run[0], run[-1]]})
                        run = []
    for i, v in enumerate(voices):
        lo, hi = v["range"]
        for note in notes[i]:
            if note["pitch"] < lo or note["pitch"] > hi:
                add("vl.range", (i,), note["tick"], "below" if note["pitch"] < lo else "above")
    key, chords = doc.get("key"), merged_spans(doc.get("chords") or [])
    if key and chords:
        tonic, mode = key["tonic_pc"], key["mode"]
        lt = (tonic + 11) % 12
        third = (tonic + (4 if mode == "major" else 3)) % 12

        def bass(c):
            x = sounding(notes[n - 1], c["tick"])
            return x["pitch"] % 12 if x else None

        for a, b in zip(chords, chords[1:]):
            tc = b["tick"]
            if a["tick"] + a["dur"] != tc or not (known(a, mode) and known(b, mode)):
                continue
            for i in range(n):
                own = [x for x in notes[i] if a["tick"] <= x["tick"] < tc]
                if not own:
                    continue
                last = own[-1]
                p = last["pitch"]
                if a["roman"] in DOMINANT and b["roman"] not in DOMINANT and p % 12 == lt:
                    r = resolution(notes[i], last, tc)
                    if r != "rest" and r != p + 1 and not (0 < i < n - 1 and b["roman"] in ("I", "i") and r == p - 4):
                        add("vl.unresolved_leading_tone", (i,), last["tick"])
                sv = a["seventh_pc"]
                if sv is not None and sv not in b["pcs"] and p % 12 == sv:
                    r = resolution(notes[i], last, tc)
                    rising = (a["roman"] == "V7" and bass(a) == (tonic + 2) % 12 and b["roman"] in ("I", "i")
                              and bass(b) == third and r in (p + 1, p + 2) and r % 12 == (tonic + 7) % 12)
                    if r != "rest" and r not in (p - 1, p - 2) and not rising:
                        add("vl.unresolved_seventh", (i,), last["tick"])
        for tf in doc.get("phrase_ends", []):
            fin = next((c for c in chords if c["tick"] == tf), None)
            pen = next((c for c in chords if c["tick"] + c["dur"] == tf), None)
            if fin is None or pen is None or not (known(fin, mode) and known(pen, mode)):
                continue
            root_pos = [bass(c) == c["root_pc"] for c in (pen, fin)]
            own = [x for x in notes[0] if tf <= x["tick"] < tf + fin["dur"]]
            top = own[-1] if own else sounding(notes[0], tf - 1)
            if top is not None and not own and top["tick"] < pen["tick"]:
                top = None
            pr, fr = pen["roman"], fin["roman"]
            authentic = bass(pen) in pen["pcs"] and fr in ("I", "i")
            sub, reasons, none = None, [], None
            if authentic and pr in ("V", "V7") and all(root_pos) and top and top["pitch"] % 12 == tonic:
                sub = "PAC"
            elif authentic and pr in ("V", "V7", "viio", "viio7"):
                sub = "IAC"
                reasons = sorted(([] if all(root_pos) else ["inversion"])
                                 + (["no_top"] if top is None else [] if top["pitch"] % 12 == tonic
                                    else ["soprano_not_tonic"])
                                 + (["leading_tone_chord"] if pr in ("viio", "viio7") else []))
            elif pr in ("V", "V7") and fr in ("vi", "VI"):
                sub = "DC"
            elif pr in ("IV", "iv") and fr in ("I", "i"):
                sub = "PC"
            elif fr == "V" and root_pos[1]:
                sub = "HC"
            else:
                sub = "none"
                none = ("v7_final" if fr == "V7" else "inverted_v_final" if fr == "V" else
                        "v_to_iv" if pr in ("V", "V7") and fr in ("IV", "iv") else "other")
            add("cad.type", (0, n - 1), tf, sub, {"iac_reason": reasons, "none_reason": none})
    return sorted(out, key=lambda f: (f["tick"], f["rule_id"], f["voices"]))


# ---------------------------------------------------------------- key procedure (section 12; used for its worked examples)

KK = ([6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88],
      [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17])
TEMPERLEY = ([5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0],
             [5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0])


def pearson_scores(x, profile):
    """[(r, tonic, mode)] for the 24 keys, best first (ties: lowest tonic, major first; decision D7)."""
    def r(a, b):
        ma, mb = sum(a) / 12, sum(b) / 12
        den = math.sqrt(sum((p - ma) ** 2 for p in a) * sum((q - mb) ** 2 for q in b))
        return sum((p - ma) * (q - mb) for p, q in zip(a, b)) / den
    out = [(r(x, [profile[m][(i - t) % 12] for i in range(12)]), t, mode)
           for t in range(12) for m, mode in ((0, "major"), (1, "minor"))]
    best = max(o[0] for o in out)
    # D7: tied with the best when within 1e-9 (absolute); ties ordered lowest tonic, major first
    return sorted(out, key=lambda s: (s[0] < best - 1e-9, -s[0] if s[0] < best - 1e-9 else 0, s[1], s[2] != "major"))


# ---------------------------------------------------------------- grid search generator

class Plant:
    """A planted instance: the case, where it is, what the step check must see there, and its label."""

    def __init__(self, case, rule, positive, hn=None, reading=None):
        self.case, self.rule, self.positive, self.hn, self.reading = case, rule, positive, hn, reading
        self.q2, self.pair, self.voice = None, None, None
        self.events = {}        # q -> frozenset of step events required at q (exactly)
        self.pred = {}          # q -> function(states) -> bool (near-miss geometry)
        self.pattern = {}       # (voice, q) -> "o" | "h" | "r"
        self.chords = {}        # chord slot -> (roman, bass)
        self.spans = {}         # q -> {(i, j): (hmin, hmax)} allowed adjacent intervals at a chord onset
        self.extend = {}        # (voice, q) -> (lo, hi) candidate range
        self.leap = {}          # q -> melodic leap limit
        self.expect = None      # function(passage) -> list of findings (construction)
        self.params = {}


class Passage:
    def __init__(self, texture, key, bars):
        self.texture, self.key, self.bars = texture, key, bars
        self.voices = [v for v, _ in TEXTURES[texture]]
        self.profiles = [p for _, p in TEXTURES[texture]]
        self.Q = bars * 4
        self.slots = []         # (start q, length q, chord) for chorale and pop
        self.pattern = []       # per voice: list of "o"/"h"/"r" per quarter
        self.phrase_ends = []
        self.states = None
        self.progression = None
        self.rhythm = None

    def slot_at(self, q):
        for s in self.slots:
            if s[0] <= q < s[0] + s[1]:
                return s
        return None

    def notes(self):
        out = []
        for v in range(len(self.voices)):
            ns = []
            for q in range(self.Q):
                p, mark = self.states[q][v], self.pattern[v][q]
                if p is None:
                    continue
                if mark == "o" or not ns or ns[-1]["tick"] + ns[-1]["dur"] != q * PPQ:
                    ns.append({"tick": q * PPQ, "dur": PPQ, "pitch": p})
                else:
                    ns[-1]["dur"] += PPQ
            out.append(ns)
        return out


def scale_pitches(key, lo, hi, mode=None):
    pcs = {(key[0] + d) % 12 for d in SCALES[mode or key[1]]}
    return [p for p in range(lo, hi + 1) if p % 12 in pcs]


def step_events(ps, q, states, cur):
    """Events of the local step check at quarter q (the grid form of the frozen definitions); states[:q] are set."""
    n = len(ps.voices)
    prev = states[q - 1] if q else None
    onset = [ps.pattern[v][q] == "o" and cur[v] is not None for v in range(n)]
    ev = set()
    for i in range(n):
        for j in range(i + 1, n):
            if cur[i] is None or cur[j] is None or not (onset[i] or onset[j]):
                continue
            h2 = cur[i] - cur[j]
            if j == i + 1:
                if h2 < 0:
                    ev.add(("inv", i, j))
                if h2 == 0:
                    ev.add(("uni", i, j))
                if j != n - 1 and abs(h2) > 12:
                    ev.add(("wide", i, j))
            if prev is None or prev[i] is None or prev[j] is None:
                continue
            du, dl = cur[i] - prev[i], cur[j] - prev[j]
            c1, c2 = abs(prev[i] - prev[j]) % 12, abs(h2) % 12
            shift = du % 12 == 0 and dl % 12 == 0
            if du * dl > 0 and c1 == c2 == 7 and not shift:
                ev.add(("pf", i, j))
            if du * dl > 0 and c1 == c2 == 0 and not shift:
                ev.add(("po", i, j))
            if (i, j) == (0, n - 1) and du * dl > 0 and c2 in (0, 7) and c1 != c2 and abs(du) >= 3 and abs(dl) >= 3:
                ev.add(("ho", "octave" if c2 == 0 else "fifth"))
    for v in range(n):
        lo, hi = PROFILES[ps.profiles[v]]
        if onset[v] and not lo <= cur[v] <= hi:
            ev.add(("range", v))
    # leading tone and seventh (sections 9-10) on the quarter grid: the change at boundary q is decided at q, or at
    # q + 1 when the voice keeps its pitch at q and re-attacks at q + 1 (the one-beat resolution window)
    for qb in (q, q - 1):
        s = ps.slot_at(qb) if qb > 0 else None
        if not s or s[0] != qb or qb - 1 < 0:
            continue
        pa = ps.slot_at(qb - 1)
        a, b = pa[2], s[2]
        p_row = states[qb - 1]
        row_b = cur if qb == q else states[qb]
        tonic = ps.key[0]
        lt = (tonic + 11) % 12
        third = (tonic + (4 if ps.key[1] == "major" else 3)) % 12
        bass_a = states[pa[0]][n - 1] if pa[0] < q else cur[n - 1]
        rising_chords = (a["roman"] == "V7" and bass_a is not None and bass_a % 12 == (tonic + 2) % 12
                         and b["roman"] in ("I", "i") and row_b[n - 1] is not None and row_b[n - 1] % 12 == third)
        for v in range(n):
            p = p_row[v] if p_row is not None else None
            if p is None:
                continue
            if qb == q:
                c = cur[v]
                if c is None:
                    continue
                if c == p:
                    nxt = ps.pattern[v][q + 1] if q + 1 < ps.Q else "r"
                    if nxt in ("r", "o"):
                        continue  # line ends, or decided at q + 1
                    r = None
                else:
                    r = c
            else:
                if prev[v] != p or ps.pattern[v][q] != "o":
                    continue
                r = None if cur[v] == p else cur[v]
                if cur[v] is None:
                    continue
            if a["roman"] in DOMINANT and b["roman"] not in DOMINANT and p % 12 == lt:
                if not (r == p + 1 or (0 < v < n - 1 and b["roman"] in ("I", "i") and r == p - 4)):
                    ev.add(("lt", v))
            sp = a["seventh_pc"]
            rising = rising_chords and r in (p + 1, p + 2) and r % 12 == (tonic + 7) % 12
            if sp is not None and sp not in b["pcs"] and p % 12 == sp and r not in (p - 1, p - 2) and not rising:
                ev.add(("s7", v))
    return frozenset(ev)


_VOICING_CACHE = {}


def voicings(ps, chd, q, plant):
    """Chord-voice pitch dicts for a chord onset (chorale: S A T B; pop: C1 C2 C3 Bs), within ranges and spans."""
    n = len(ps.voices)
    idx = list(range(0 if ps.texture == "chorale" else 1, n))
    ranges = [plant.extend.get((v, q), PROFILES[ps.profiles[v]]) for v in idx]
    spans = []
    for k in range(len(idx) - 1):
        i, j = idx[k], idx[k + 1]
        spans.append(plant.spans.get(q, {}).get((i, j), (1, 12) if j != n - 1 else (1, 36)))
    req = set(chd["pcs"]) if len(chd["pcs"]) == 3 else {chd["pcs"][0], chd["pcs"][1], chd["pcs"][3]}
    resting = tuple(ps.pattern[v][q] == "r" for v in idx)
    ck = (tuple(chd["pcs"]), chd["bass_pc"], tuple(ranges), tuple(spans), resting)
    if ck in _VOICING_CACHE:
        return _VOICING_CACHE[ck]
    out = []

    def rec(k, acc):  # acc: pitches of idx[k+1:], from the voice just below upwards is acc[0]
        if k < 0:
            if req <= {p % 12 for p in acc if p is not None}:
                out.append(dict(zip(idx, acc)))
            return
        if resting[k]:
            rec(k - 1, [None] + acc)
            return
        lo, hi = ranges[k]
        below = acc[0] if acc else None
        for p in range(lo, hi + 1):
            if k == len(idx) - 1 and p % 12 != chd["bass_pc"]:
                continue
            if k < len(idx) - 1 and p % 12 not in chd["pcs"]:
                continue
            if below is not None and not spans[k][0] <= p - below <= spans[k][1]:
                continue
            rec(k - 1, [p] + acc)
    rec(len(idx) - 1, [])
    _VOICING_CACHE[ck] = out
    return out


def candidates(ps, q, states, plant, rng):
    """Every state the grid may take at quarter q (held voices keep their pitch, resting voices None), shuffled."""
    n = len(ps.voices)
    prev = states[q - 1] if q else None
    s = ps.slot_at(q)
    parts = [{}]
    if s is not None and s[0] == q:
        parts = voicings(ps, s[2], q, plant)
    out = []
    free = [v for v in range(n) if ps.pattern[v][q] == "o" and not (parts and v in parts[0])]
    options = []
    for v in free:
        lo, hi = plant.extend.get((v, q), PROFILES[ps.profiles[v]])
        options.append(scale_pitches(ps.key, lo, hi) if s is None else
                       [p for p in range(lo, hi + 1) if p % 12 in s[2]["pcs"]])
    combos = [[]]
    for opts in options:
        combos = [c + [p] for c in combos for p in opts]
    for part in parts:
        if any(ps.pattern[v][q] == "h" and (prev is None or part[v] != prev[v]) for v in part):
            continue  # a held voice keeps its pitch across the chord change
        for combo in combos:
            t = []
            for v in range(n):
                mark = ps.pattern[v][q]
                if v in part:
                    t.append(part[v])
                elif mark == "r":
                    t.append(None)
                elif mark == "h":
                    t.append(prev[v] if prev else None)
                else:
                    t.append(combo[free.index(v)])
            out.append(tuple(t))
    return shuffled(rng, out)


def last_pitch(states, q, v):
    for k in range(q - 1, -1, -1):
        if states[k][v] is not None:
            return states[k][v]
    return None


def search(ps, plant, rng, budget=4000):
    n = len(ps.voices)
    states = [None] * ps.Q
    count = [0]

    def ok(q, cand):
        for v in range(n):
            if ps.pattern[v][q] == "o" and cand[v] is not None:
                lp = last_pitch(states, q, v)
                limit = plant.leap.get(q, 12 if v == n - 1 else 7)
                if lp is not None and abs(cand[v] - lp) > limit:
                    return False
        if step_events(ps, q, states, cand) != plant.events.get(q, frozenset()):
            return False
        states[q] = cand
        good = plant.pred[q](states) if q in plant.pred else True
        states[q] = None
        return good

    def rec(q):
        if q == ps.Q:
            return True
        for cand in candidates(ps, q, states, plant, rng):
            count[0] += 1
            if count[0] > budget:
                return False
            if not ok(q, cand):
                continue
            states[q] = cand
            if rec(q + 1):
                return True
            states[q] = None
        return False

    if rec(0):
        ps.states = states
        return True
    return False


# ---------------------------------------------------------------- textures, rhythms and plants

def base_passage(texture, key, rng, cadence=False):
    ps = Passage(texture, key, 4)
    n = len(ps.voices)
    if texture == "two_voice":
        ps.rhythm = pick(rng, ["r4q", "rq_h", "rh_q"])
        upper = "o" if ps.rhythm in ("r4q", "rq_h") else "oh"
        lower = "o" if ps.rhythm in ("r4q", "rh_q") else "oh"
        ps.pattern = [[(upper * 16)[q] for q in range(16)], [(lower * 16)[q] for q in range(16)]]
        return ps
    ps.progression = pick(rng, sorted(PROGRESSIONS))
    romans = PROGRESSIONS[ps.progression].split()
    if cadence:
        ps.slots = [(2 * k, 2, chord(key, romans[k])) for k in range(6)] + [(12, 4, chord(key, "I"))]
        ps.phrase_ends = [12 * PPQ]
    else:
        ps.slots = [(2 * k, 2, chord(key, romans[k])) for k in range(8)]
    starts = {s[0] for s in ps.slots}
    for v in range(n):
        melody = texture == "pop" and v == 0
        ps.pattern.append(["o" if ((melody and not (cadence and q > 12)) or q in starts) else "h" for q in range(16)])
    return ps


def set_chords(ps, plant):
    for k, (roman, bass) in plant.chords.items():
        start, length, _ = ps.slots[k]
        ps.slots[k] = (start, length, chord(ps.key, roman, bass))


def onset_q(ps, v, q):
    while ps.pattern[v][q] != "o":
        q -= 1
    return q


def pairs_for(ps, kind):
    n = len(ps.voices)
    if ps.texture == "pop" and kind == "any":
        return [(0, n - 1)]
    if kind == "any":
        return [(i, j) for i in range(n) for j in range(i + 1, n)]
    if kind == "adjacent":
        return [(i, i + 1) for i in range(n - 1)]
    if kind == "upper_adjacent":
        return [(i, i + 1) for i in range(n - 2)]
    if kind == "inner":
        return [(i, j) for i in range(n) for j in range(i + 1, n) if (i, j) != (0, n - 1)]
    raise ValueError(kind)


def cls(h):
    return abs(h) % 12


def bounds_in_key(profile, key):
    pcs = {(key[0] + d) % 12 for d in SCALES[key[1]]}
    return [b for b in PROFILES[profile] if b % 12 in pcs]


def plant_positions(case, texture):
    """Quarters where `case` may be planted: every grid position its shape fits, first and last included."""
    if texture == "two_voice":
        lo, hi = (2 if case.endswith("across_rest") else 1), 15
        if case in ("vc.two", "hn.adjacent_unison", "hn.voice_overlap"):
            hi = 13
        if case in ("hn.crossing_one_onset", "vc.long"):
            hi = 12
        return list(range(lo, hi + 1))
    if case == "hn.oblique_fifth":
        return list(range(1, 16, 2))  # one voice leaps while the other holds inside a chord span
    lo, hi = 2, 14
    if CASES[case][0] in ("vl.unresolved_leading_tone", "vl.unresolved_seventh"):
        lo = 4
    if case in ("vc.two", "hn.adjacent_unison", "sp.run"):
        hi = 12
    if case in ("vc.long", "hn.lt_line_ends"):
        hi = 10 if case == "vc.long" else 12  # the run, or the rest and the next onset, fit before the end
    return list(range(lo, hi + 1, 2))


def make_plant(case, ps, rng):
    """The plant of `case` in passage `ps` (theory-fixtures.md section 7)."""
    n = len(ps.voices)
    step = 1 if ps.texture == "two_voice" else 2
    q2 = pick(rng, plant_positions(case, ps.texture))
    rule, positive, hn, reading = CASES[case]
    pl = Plant(case, rule, positive, hn, reading)
    pl.q2 = q2

    def pair_case(kind, check, ev_name=None, both_onset=True):
        i, j = pick(rng, pairs_for(ps, kind))
        pl.pair = (i, j)
        if both_onset:
            pl.pattern[(i, q2)] = pl.pattern[(j, q2)] = "o"
        pl.pred[q2] = lambda st: check(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j])
        if ev_name:
            pl.events[q2] = frozenset({(ev_name, i, j)})
            pl.expect = lambda p: [finding(rule, [p.voices[i], p.voices[j]], [i, j], q2 * PPQ)]
        return i, j

    def motion(a_i, a_j, b_i, b_j):
        if None in (a_i, a_j, b_i, b_j):
            return None
        return a_i - a_j, b_i - b_j, b_i - a_i, b_j - a_j

    def fifth_like(c, test):
        def check(a_i, a_j, b_i, b_j):
            m = motion(a_i, a_j, b_i, b_j)
            return m is not None and test(*m)
        return check

    if case == "pf.step":
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and du == dl and abs(du) <= 2), "pf")
    elif case == "pf.leap":
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and du == dl and 3 <= abs(du) <= 5), "pf")
    elif case == "pf.compound":
        pl.leap[q2] = 14
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and abs(h1) != abs(h2) and du * dl > 0), "pf")
    elif case == "hn.contrary_fifths":
        pl.leap[q2] = 12
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and abs(h1) > abs(h2) and du * dl < 0))
    elif case == "hn.fifth_to_twelfth_contrary":
        pl.leap[q2] = 12
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and abs(h1) < abs(h2) and du * dl < 0))
    elif case == "pf.crossed":  # a parallel on a crossed pair: signed +7 -> -7 (theory-definitions.md 3c)
        crossed = fifth_like(7, lambda h1, h2, du, dl: h1 > 0 and h2 < 0 and cls(h1) == cls(h2) == 7 and du * dl > 0)
        k = q2 // 2
        options = [(pair, r1, r2) for pair in pairs_for(ps, "upper_adjacent")
                   for r1 in ("I", "ii", "iii", "IV", "V", "vi") for r2 in ("I", "ii", "iii", "IV", "V", "vi")
                   if r1 != r2]
        for (i, j), r1, r2 in shuffled(rng, options):  # the chord pair is drawn among those the ranges allow
            pl.spans[q2] = {(i, j): (-19, -1)}
            c1, c2 = chord(ps.key, r1), chord(ps.key, r2)
            if any(crossed(a.get(i), a.get(j), b.get(i), b.get(j)) for a in voicings(ps, c1, q2 - 2, pl)
                   for b in voicings(ps, c2, q2, pl)):
                break
        pl.pair = (i, j)
        pl.chords.update({k - 1: (r1, "root"), k: (r2, "root")})
        pl.params["chords"] = [r1, r2]
        pl.pattern[(i, q2)] = pl.pattern[(j, q2)] = "o"
        pl.leap[q2] = 19
        pl.events[q2] = frozenset({("pf", i, j), ("inv", i, j)})
        pl.pred[q2] = lambda st: crossed(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j])
        pl.expect = lambda p: [finding(rule, [p.voices[i], p.voices[j]], [i, j], q2 * PPQ)]
    elif case == "hn.octave_shift_fifth":
        pl.leap[q2] = 12
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 7 and du == dl and abs(du) == 12))
    elif case == "hn.oblique_fifth":  # 7 -> 19 (or 19 -> 7): one voice leaps an octave, the other holds
        pl.leap[q2] = 12
        if ps.texture == "two_voice":
            i, j = 0, 1
            mover, holder = pick(rng, [(0, 1), (1, 0)])
        else:  # inside a chord span the bass leaps an octave under a held upper voice
            i, j = rng.below(n - 1), n - 1
            mover, holder = j, i
        pl.pair = (i, j)
        pl.pattern[(mover, q2)] = "o"
        pl.pattern[(holder, q2)] = "h"
        pl.pred[q2] = lambda st: (lambda m: m is not None and cls(m[0]) == cls(m[1]) == 7 and m[2] * m[3] == 0
                                  and abs(m[2] + m[3]) == 12)(motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]))
    elif case == "hn.unequal_fifths":
        if ps.texture != "two_voice":  # a class-6 interval needs a tritone in the new chord
            pl.chords[q2 // 2] = ("V7", "third" if ps.texture == "pop" else "root")
        pair_case("any", fifth_like(7, lambda h1, h2, du, dl: cls(h1) == 7 and cls(h2) == 6 and du * dl > 0))
    elif case in ("hn.fifths_across_rest", "hn.octaves_across_rest"):
        want = 7 if case == "hn.fifths_across_rest" else 0
        i, j = pick(rng, pairs_for(ps, "any"))
        pl.pair = (i, j)
        pl.pattern.update({(j, q2 - 2): "o", (j, q2 - 1): "r", (j, q2): "o", (i, q2 - 2): "o", (i, q2 - 1): "h", (i, q2): "o"})

        def across(st, i=i, j=j):
            a, b = st[q2 - 2], st[q2]
            if None in (a[i], a[j], b[i], b[j]):
                return False
            du, dl = b[i] - a[i], b[j] - a[j]
            return cls(a[i] - a[j]) == cls(b[i] - b[j]) == want and a[i] != a[j] and du * dl > 0
        pl.pred[q2] = across
    elif case == "po.octave":
        pair_case("any", fifth_like(0, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 0 and h1 == h2 != 0 and du == dl and du != 0), "po")
    elif case == "po.unison_octave":
        i, j = pick(rng, pairs_for(ps, "adjacent"))
        pl.pair = (i, j)
        qa = q2 - step
        pl.spans[qa] = {(i, j): (0, 0)}
        pl.events[qa] = frozenset({("uni", i, j)})
        pl.pattern.update({(i, qa): "o", (j, qa): "o", (i, q2): "o", (j, q2): "o"})
        pl.pred[q2] = lambda st: (lambda m: m is not None and m[0] == 0 and abs(m[1]) == 12 and m[2] * m[3] > 0)(
            motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j]))
        pl.events[q2] = frozenset({("po", i, j)})
        pl.leap[q2] = 14
        pl.expect = lambda p: [finding(rule, [p.voices[i], p.voices[j]], [i, j], q2 * PPQ)]
    elif case == "po.double":
        pl.leap[q2] = 14
        pair_case("any", fifth_like(0, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 0 and abs(h1) != abs(h2) and h1 != 0 and du * dl > 0), "po")
    elif case == "hn.static_doubled_octave":
        pair_case("any", fifth_like(0, lambda h1, h2, du, dl: cls(h1) == 0 and h1 != 0 and du == 0 and dl == 0))
    elif case == "hn.contrary_octaves":
        pl.leap[q2] = 12
        pair_case("any", fifth_like(0, lambda h1, h2, du, dl: cls(h1) == cls(h2) == 0 and h1 != 0 and h2 != 0 and du * dl < 0))
    elif case in ("ho.octave", "ho.fifth", "hn.hidden_upper_step", "hn.hidden_lower_step", "hn.hidden_inner"):
        target = 7 if case == "ho.fifth" else None
        kind = "inner" if case == "hn.hidden_inner" else "outer"
        if kind == "outer":
            i, j = 0, n - 1
        else:
            i, j = pick(rng, pairs_for(ps, "inner"))
        pl.pair = (i, j)
        pl.pattern[(i, q2)] = pl.pattern[(j, q2)] = "o"
        wanted = target if target is not None else (0 if case == "ho.octave" else pick(rng, [0, 7]))
        steps = {"ho.octave": (3, 3), "ho.fifth": (3, 3), "hn.hidden_upper_step": (1, 3),
                 "hn.hidden_lower_step": (3, 1), "hn.hidden_inner": (3, 3)}[case]

        def hidden(st, i=i, j=j):
            m = motion(st[q2 - 1][i], st[q2 - 1][j], st[q2][i], st[q2][j])
            if m is None:
                return False
            h1, h2, du, dl = m
            ok_u = abs(du) >= 3 if steps[0] == 3 else 1 <= abs(du) <= 2
            ok_l = abs(dl) >= 3 if steps[1] == 3 else 1 <= abs(dl) <= 2
            return du * dl > 0 and cls(h2) == wanted and cls(h1) != wanted and ok_u and ok_l
        pl.pred[q2] = hidden
        pl.params["interval_class"] = wanted
        if case.startswith("ho."):
            sub = "octave" if wanted == 0 else "fifth"
            pl.events[q2] = frozenset({("ho", sub)})
            pl.expect = lambda p: [finding(rule, [p.voices[0], p.voices[n - 1]], [0, n - 1], q2 * PPQ, sub)]
    elif case in ("vc.two", "vc.long", "hn.crossing_one_onset", "hn.adjacent_unison"):
        i, j = pick(rng, pairs_for(ps, "adjacent"))
        pl.pair = (i, j)
        length = {"vc.two": 2, "vc.long": 3, "hn.crossing_one_onset": 1, "hn.adjacent_unison": 2}[case]
        ev = "uni" if case == "hn.adjacent_unison" else "inv"
        for k in range(length):
            q = q2 + k * step
            pl.pattern[(i, q)] = pl.pattern[(j, q)] = "o"
            pl.events[q] = frozenset({(ev, i, j)})
            pl.spans[q] = {(i, j): (-7, -1) if ev == "inv" else (0, 0)}
        if ps.texture == "two_voice":
            for q in range(q2 - 1, q2 + length + 1):
                pl.pattern[(0, q)] = pl.pattern[(1, q)] = "o"
        if case.startswith("vc."):
            pl.expect = lambda p: [finding(rule, [p.voices[i], p.voices[j]], [i, j], q2 * PPQ, None,
                                           {"run": [q2 * PPQ, (q2 + (length - 1) * step) * PPQ]})]
    elif case == "hn.voice_overlap":
        i, j = pick(rng, pairs_for(ps, "adjacent"))
        pl.pair = (i, j)
        pl.pattern[(i, q2)] = pl.pattern[(j, q2)] = "o"
        pl.pred[q2] = lambda st: None not in (st[q2 - 1][i], st[q2][j], st[q2][i]) and st[q2][j] > st[q2 - 1][i] \
            and st[q2][i] > st[q2][j]
    elif case in ("sp.one", "sp.run", "hn.spacing_exact_octave", "hn.spacing_bass_pair"):
        if case == "hn.spacing_bass_pair":
            i, j = n - 2, n - 1
        else:
            i, j = pick(rng, pairs_for(ps, "upper_adjacent"))
        pl.pair = (i, j)
        length = 2 if case == "sp.run" else 1
        for k in range(length):
            q = q2 + k * step
            pl.pattern[(i, q)] = pl.pattern[(j, q)] = "o"
            if case.startswith("sp."):
                pl.events[q] = frozenset({("wide", i, j)})
                pl.spans[q] = {(i, j): (13, 16)}
            elif case == "hn.spacing_exact_octave":
                pl.spans[q] = {(i, j): (12, 12)}
                pl.pred[q] = lambda st, q=q: st[q][i] is not None and st[q][j] is not None and st[q][i] - st[q][j] == 12
            else:
                pl.spans[q] = {(i, j): (13, 24)}
                pl.pred[q] = lambda st, q=q: None not in (st[q][i], st[q][j]) and st[q][i] - st[q][j] > 12
        if ps.texture == "pop" and i == 0 and case.startswith("sp."):  # melody quarters: hold the wide note
            for k in range(length):
                pl.pattern[(0, q2 + k * step + 1)] = "h"
        if case.startswith("sp."):
            pl.expect = lambda p: [finding(rule, [p.voices[i], p.voices[j]], [i, j], q2 * PPQ, None,
                                           {"run": [q2 * PPQ, (q2 + (length - 1) * step) * PPQ]})]
    elif case in ("rg.above", "rg.below", "hn.range_on_bound"):
        if case == "hn.range_on_bound":  # a voice with a profile bound inside the key's collection
            v = pick(rng, [u for u in range(n) if bounds_in_key(ps.profiles[u], ps.key)])
        else:
            v = rng.below(n)
        pl.voice = v
        lo, hi = PROFILES[ps.profiles[v]]
        pl.pattern[(v, q2)] = "o"
        if case == "rg.above":
            pl.extend[(v, q2)] = (hi + 1, hi + 3)
            pl.events[q2] = frozenset({("range", v)})
        elif case == "rg.below":
            pl.extend[(v, q2)] = (lo - 3, lo - 1)
            pl.events[q2] = frozenset({("range", v)})
        else:
            bound = pick(rng, bounds_in_key(ps.profiles[v], ps.key))
            if ps.slots:  # the chord at the plant holds the bound (as its bass when v is the lowest voice)
                fits = [(r, b) for r in ("I", "ii", "iii", "IV", "V", "vi") for b in ("root", "third", "fifth")
                        if (chord(ps.key, r, b)["bass_pc"] if v == n - 1 else
                            (b == "root" and bound % 12 in chord(ps.key, r)["pcs"])) == (bound % 12 if v == n - 1
                                                                                      else True)]
                pl.chords[q2 // 2] = pick(rng, fits)
            pl.extend[(v, q2)] = (bound, bound)
            pl.params["bound"] = bound
        if case != "hn.range_on_bound":
            sub = "above" if case == "rg.above" else "below"
            pl.expect = lambda p: [finding(rule, [p.voices[v]], [v], q2 * PPQ, sub)]
        pl.leap[q2] = 12
        pl.leap[q2 + step] = 12
    elif case in ("lt.top", "lt.inner", "lt.inner_down_not_i", "hn.lt_line_ends", "hn.inner_lt_descends",
                  "hn.lt_held_dominant", "hn.lt_non_dominant"):
        k = q2 // 2
        lt = (ps.key[0] + 11) % 12
        if case == "hn.lt_non_dominant":
            pl.chords.update({k - 1: ("iii", "root"), k: (pick(rng, ["vi", "IV"]), "root")})
        elif case == "hn.lt_held_dominant":
            pl.chords.update({k - 2: ("V", "root"), k - 1: ("V7", "root"), k: ("I", "root")})
        elif case == "lt.inner_down_not_i":  # degree 5 is a chord tone of iii (III), not of vi
            pl.chords.update({k - 1: ("V", "root"), k: ("iii", "root")})
        elif case == "hn.inner_lt_descends":
            pl.chords.update({k - 1: ("V", "root"), k: ("I", "root")})
        else:
            pl.chords.update({k - 1: ("V", "root"), k: (pick(rng, ["I", "vi"]), "root")})
        if case in ("lt.top", "hn.lt_line_ends"):
            v = 0
        else:
            v = 1 + rng.below(n - 2)
        pl.voice = v
        if case == "hn.lt_line_ends":
            pl.pattern[(v, q2)] = pl.pattern[(v, q2 + 1)] = "r"
            if ps.texture == "pop":
                pl.pattern[(v, q2 + 2)] = "o"

        def lt_pred(st, v=v):
            p, c = st[q2 - 1][v], st[q2][v]
            if p is None or p % 12 != lt:
                return False
            if case in ("hn.inner_lt_descends", "lt.inner_down_not_i"):
                return c == p - 4
            if case == "hn.lt_held_dominant":
                return st[q2 - 3][v] == p and c == p + 1 and ps.pattern[v][q2 - 2] == "o"
            if case == "hn.lt_non_dominant":
                return c is not None and c != p + 1
            if case == "hn.lt_line_ends":
                return c is None
            return c is not None and c != p + 1 and c != p - 4
        pl.pred[q2] = lt_pred
        if case.startswith("lt."):
            pl.events[q2] = frozenset({("lt", v)})
            pl.expect = lambda p: [finding(rule, [p.voices[v]], [v], onset_q(p, v, q2 - 1) * PPQ)]
    elif case in ("s7.up", "s7.leap", "hn.seventh_held_chord_tone", "hn.seventh_resolved", "hn.seventh_rising_43"):
        k = q2 // 2
        if case == "hn.seventh_rising_43":
            pl.chords.update({k - 1: ("V7", "fifth"), k: ("I", "third")})
        elif case == "s7.leap":
            pl.chords.update({k - 1: ("ii7", "root"), k: ("V", "root")})
        elif case == "hn.seventh_held_chord_tone":
            pl.chords.update({k - 2: ("V7", "root"), k - 1: ("V7", "fifth"), k: ("I", "root")})
        else:
            pl.chords.update({k - 1: ("V7", "root"), k: ("I", "root")})
        v = rng.below(n - 1) if case == "hn.seventh_rising_43" else rng.below(n)
        pl.voice = v
        tonic = ps.key[0]

        def s7_pred(st, v=v):
            s = ps.slots[k - 1][2]["seventh_pc"]
            p, c = st[q2 - 1][v], st[q2][v]
            if p is None or c is None or p % 12 != s:
                return False
            if case == "s7.up":
                return c in (p + 1, p + 2)
            if case == "s7.leap":
                return abs(c - p) >= 3
            if case == "hn.seventh_held_chord_tone":
                return st[q2 - 3][v] == p and c in (p - 1, p - 2)
            if case == "hn.seventh_rising_43":
                return c in (p + 1, p + 2) and c % 12 == (tonic + 7) % 12
            return c in (p - 1, p - 2)
        pl.pred[q2] = s7_pred
        pl.leap[q2] = 12
        if case.startswith("s7."):
            pl.events[q2] = frozenset({("s7", v)})
            pl.expect = lambda p: [finding(rule, [p.voices[v]], [v], onset_q(p, v, q2 - 1) * PPQ)]
    elif case.startswith("cd.") or case.startswith("hn.cadence"):
        tonic = ps.key[0]
        top_tonic = None
        sub, reasons, none = None, [], None
        if case == "cd.pac":
            pen, fin, sub, top_tonic = ("V", "root"), ("I", "root"), "PAC", True
        elif case == "cd.pac_appoggiatura":  # the top is the last onset in the final span (definitions 11f)
            pen, fin, sub, top_tonic = ("V", "root"), ("I", "root"), "PAC", None
            pl.pattern[(0, 13)] = "o"
            pl.pred[13] = lambda st: None not in (st[12][0], st[13][0]) and st[12][0] % 12 != tonic and \
                st[13][0] % 12 == tonic
        elif case == "cd.iac_top":
            pen, fin, sub, top_tonic, reasons = ("V", "root"), ("I", "root"), "IAC", False, ["soprano_not_tonic"]
        elif case == "cd.iac_inv":
            pen, fin, sub, top_tonic, reasons = ("V", "third"), ("I", "root"), "IAC", True, ["inversion"]
        elif case == "cd.iac_vii":
            pen, fin, sub, top_tonic, reasons = ("viio", "root"), ("I", "root"), "IAC", True, ["leading_tone_chord"]
        elif case == "cd.hc":
            pen, fin, sub = (pick(rng, ["I", "IV", "ii"]), "root"), ("V", "root"), "HC"
        elif case == "cd.pc":
            pen, fin, sub = ("IV", "root"), ("I", "root"), "PC"
        elif case == "cd.dc":
            pen, fin, sub = ("V", "root"), ("vi", "root"), "DC"
        elif case == "hn.cadence_v7_end":
            pen, fin, sub, none = (pick(rng, ["I", "IV", "ii"]), "root"), ("V7", "root"), "none", "v7_final"
        elif case == "hn.cadence_v_inverted_end":
            pen, fin, sub, none = (pick(rng, ["I", "IV"]), "root"), ("V", "third"), "none", "inverted_v_final"
        elif case == "hn.cadence_v_departure":
            pen, fin, sub, none = ("V", "root"), ("IV", "root"), "none", "v_to_iv"
        else:  # hn.cadence_midphrase: V -> I inside the phrase, the phrase ends I -> IV
            pen, fin, sub, none = ("I", "root"), ("IV", "root"), "none", "other"
            pl.chords.update({2: ("V", "root"), 3: ("I", "root")})
        pl.chords.update({5: pen, 6: fin})
        pl.q2 = 12
        if top_tonic is not None:
            pl.pred[12] = lambda st: st[12][0] is not None and (st[12][0] % 12 == tonic) == top_tonic
        pl.params.update(iac_reason=reasons, none_reason=none)
        pl.expect = lambda p: [finding(rule, [p.voices[0], p.voices[-1]], [0, n - 1], 12 * PPQ, sub,
                                       {"iac_reason": reasons, "none_reason": none})]
    else:
        raise ValueError("unknown case " + case)
    if pl.expect is None:
        pl.expect = lambda p: []
    return pl


# case -> (rule, positive, hard-negative id, reading under which it would be a finding), plus textures
CASES = {
    "pf.step": ("vl.parallel_fifths", True, None, None), "pf.leap": ("vl.parallel_fifths", True, None, None),
    "pf.compound": ("vl.parallel_fifths", True, None, None), "pf.crossed": ("vl.parallel_fifths", True, None, None),
    "hn.octave_shift_fifth": ("vl.parallel_fifths", False, "hn.octave_shift_fifth", None),
    "hn.contrary_fifths": ("vl.parallel_fifths", False, "hn.contrary_fifths", "consecutive"),
    "hn.fifth_to_twelfth_contrary": ("vl.parallel_fifths", False, "hn.fifth_to_twelfth_contrary", "consecutive"),
    "hn.fifths_across_rest": ("vl.parallel_fifths", False, "hn.fifths_across_rest", "rest_bridged"),
    "hn.oblique_fifth": ("vl.parallel_fifths", False, "hn.oblique_fifth", None),
    "hn.unequal_fifths": ("vl.parallel_fifths", False, "hn.unequal_fifths", None),
    "po.octave": ("vl.parallel_octaves_unisons", True, None, None),
    "po.unison_octave": ("vl.parallel_octaves_unisons", True, None, None),
    "po.double": ("vl.parallel_octaves_unisons", True, None, None),
    "hn.static_doubled_octave": ("vl.parallel_octaves_unisons", False, "hn.static_doubled_octave", None),
    "hn.contrary_octaves": ("vl.parallel_octaves_unisons", False, "hn.contrary_octaves", "consecutive"),
    "hn.octaves_across_rest": ("vl.parallel_octaves_unisons", False, "hn.octaves_across_rest", "rest_bridged"),
    "ho.octave": ("vl.hidden_outer", True, None, None), "ho.fifth": ("vl.hidden_outer", True, None, None),
    "hn.hidden_upper_step": ("vl.hidden_outer", False, "hn.hidden_upper_step", None),
    "hn.hidden_lower_step": ("vl.hidden_outer", False, "hn.hidden_lower_step", "upper_step"),
    "hn.hidden_inner": ("vl.hidden_outer", False, "hn.hidden_inner", None),
    "vc.two": ("vl.voice_crossing", True, None, None), "vc.long": ("vl.voice_crossing", True, None, None),
    "hn.crossing_one_onset": ("vl.voice_crossing", False, "hn.crossing_one_onset", "strict"),
    "hn.adjacent_unison": ("vl.voice_crossing", False, "hn.adjacent_unison", None),
    "hn.voice_overlap": ("vl.voice_crossing", False, "hn.voice_overlap", None),
    "sp.one": ("vl.spacing_upper", True, None, None), "sp.run": ("vl.spacing_upper", True, None, None),
    "hn.spacing_exact_octave": ("vl.spacing_upper", False, "hn.spacing_exact_octave", None),
    "hn.spacing_bass_pair": ("vl.spacing_upper", False, "hn.spacing_bass_pair", None),
    "rg.above": ("vl.range", True, None, None), "rg.below": ("vl.range", True, None, None),
    "hn.range_on_bound": ("vl.range", False, "hn.range_on_bound", None),
    "lt.top": ("vl.unresolved_leading_tone", True, None, None),
    "lt.inner": ("vl.unresolved_leading_tone", True, None, None),
    "lt.inner_down_not_i": ("vl.unresolved_leading_tone", True, None, None),
    "hn.lt_line_ends": ("vl.unresolved_leading_tone", False, "hn.lt_line_ends", None),
    "hn.inner_lt_descends": ("vl.unresolved_leading_tone", False, "hn.inner_lt_descends", None),
    "hn.lt_held_dominant": ("vl.unresolved_leading_tone", False, "hn.lt_held_dominant", None),
    "hn.lt_non_dominant": ("vl.unresolved_leading_tone", False, "hn.lt_non_dominant", None),
    "s7.up": ("vl.unresolved_seventh", True, None, None), "s7.leap": ("vl.unresolved_seventh", True, None, None),
    "hn.seventh_held_chord_tone": ("vl.unresolved_seventh", False, "hn.seventh_held_chord_tone", None),
    "hn.seventh_resolved": ("vl.unresolved_seventh", False, "hn.seventh_resolved", None),
    "hn.seventh_rising_43": ("vl.unresolved_seventh", False, "hn.seventh_rising_43", None),
    "cd.pac": ("cad.type", True, None, None), "cd.pac_appoggiatura": ("cad.type", True, None, None),
    "cd.iac_top": ("cad.type", True, None, None),
    "cd.iac_inv": ("cad.type", True, None, None), "cd.iac_vii": ("cad.type", True, None, None),
    "cd.hc": ("cad.type", True, None, None), "cd.pc": ("cad.type", True, None, None),
    "cd.dc": ("cad.type", True, None, None),
    "hn.cadence_v7_end": ("cad.type", False, "hn.cadence_v7_end", "hc_v7"),
    "hn.cadence_v_inverted_end": ("cad.type", False, "hn.cadence_v_inverted_end", None),
    "hn.cadence_v_departure": ("cad.type", False, "hn.cadence_v_departure", "dc_broad"),
    "hn.cadence_midphrase": ("cad.type", False, "hn.cadence_midphrase", None),
}
ALL3 = ["two_voice", "chorale", "pop"]
CASE_TEXTURES = {c: ALL3 for c in CASES}
CASE_TEXTURES.update({c: ["two_voice", "chorale"] for c in ("pf.compound", "po.unison_octave", "vc.two",
                                                             "vc.long", "hn.crossing_one_onset", "hn.adjacent_unison",
                                                             "hn.voice_overlap")})
CASE_TEXTURES["vc.long"] = ["chorale"]
CASE_TEXTURES.update({c: ["chorale", "pop"] for c in CASES if CASES[c][0] in (
    "vl.unresolved_leading_tone", "cad.type", "vl.spacing_upper") or c == "hn.hidden_inner"})
CASE_TEXTURES["hn.lt_line_ends"] = ["pop"]
CASE_TEXTURES["pf.crossed"] = ["chorale"]
CASE_TEXTURES["hn.octave_shift_fifth"] = ["two_voice"]
CASE_TEXTURES["hn.static_doubled_octave"] = ["two_voice", "chorale"]
CASE_TEXTURES.update({c: ["chorale"] for c in CASES if CASES[c][0] == "vl.unresolved_seventh"})


def rule_cases(rule, positive):
    return [c for c in CASES if CASES[c][0] == rule and CASES[c][1] == positive]


def applicable(ps):
    rules = list(RULES)
    na = {}
    if ps.texture == "two_voice":
        na.update({"vl.spacing_upper": "no_upper_pair", "vl.unresolved_leading_tone": "no_chord_map",
                   "vl.unresolved_seventh": "no_chord_map", "cad.type": "no_chord_map"})
    elif not ps.phrase_ends:
        na["cad.type"] = "no_phrase_end"
    return [r for r in rules if r not in na], na


def build_rule_passage(case, texture, key, seed, defs):
    rng = RandomStream(seed)
    rejected = restarts = 0
    while True:
        cadence = CASES[case][0] == "cad.type"
        ps = base_passage(texture, key, rng, cadence)
        plant = make_plant(case, ps, rng)
        set_chords(ps, plant)
        for (v, q), mark in plant.pattern.items():
            ps.pattern[v][q] = mark
        if not search(ps, plant, rng):
            restarts += 1
            if restarts > 400:
                raise RuntimeError("no passage for %s %s %s" % (case, texture, key))
            continue
        doc = note_list(ps, "", key)
        expected = plant.expect(ps)
        if sorted(map(match_key, detect(doc))) != sorted(map(match_key, expected)):
            rejected += 1
            continue
        return ps, plant, expected, rejected, restarts


# ---------------------------------------------------------------- key passages and contradictions

def walk(rng, key, length_q, mode=None, start_degree=0, end_degree=0, lo=60, hi=79):
    """A seeded walk on scale degrees (steps of 1-2 degrees, some leaps of 3), as pitches."""
    pitches = scale_pitches(key, lo, hi, mode)
    tonic_pc = key[0]
    scale = SCALES[mode or key[1]]
    start_pc = (tonic_pc + scale[start_degree]) % 12
    idx = pick(rng, [i for i, p in enumerate(pitches) if p % 12 == start_pc])
    out = [pitches[idx]]
    for _ in range(length_q - 2):
        r = rng.below(100)
        move = -2 if r < 20 else -1 if r < 50 else 1 if r < 80 else 2
        if rng.below(100) < 15:
            move = pick(rng, [-3, 3])
        idx = min(max(idx + move, 0), len(pitches) - 1)
        out.append(pitches[idx])
    end_pc = (tonic_pc + scale[end_degree]) % 12
    finals = [p for p in pitches if p % 12 == end_pc]
    out.append(min(finals, key=lambda p: abs(p - out[-1])))
    return out


def block(rng, key, roman_list, slot_q, bass=True, mode=None):
    """Block chords (three voices) and a root bass, one chord per slot of slot_q quarters."""
    chords, voices = [], [[], [], []] + ([[]] if bass else [])
    for k, roman in enumerate(roman_list):
        if mode in ("dorian", "mixolydian"):
            off = {"i": 0, "IV": 5, "I": 0, "bVII": 10}[roman]
            ivs = [0, 3, 7] if roman == "i" else [0, 4, 7]
            root = (key[0] + off) % 12
            c = {"roman": roman, "root_pc": root, "pcs": [(root + i) % 12 for i in ivs], "bass_pc": root,
                 "seventh_pc": None, "symbol": NAMES[root] + SUFFIX[tuple(ivs)]}
        else:
            c = chord(key, roman)
        tick, dur = k * slot_q * PPQ, slot_q * PPQ
        c = dict(c, tick=tick, dur=dur)
        chords.append(c)
        r0 = 55 + (c["root_pc"] - 55) % 12  # close root position, root between G3 and F#4
        tones = [r0 + (pc - c["root_pc"]) % 12 for pc in c["pcs"][:3]]
        for m in range(3):
            voices[2 - m].append({"tick": tick, "dur": dur, "pitch": tones[m]})
        if bass:
            voices[3].append({"tick": tick, "dur": dur, "pitch": 36 + (c["root_pc"] - 36) % 12})
    return chords, voices


def melody_notes(rng, pitches, total_q):
    """Quarter notes, with the last note held to fill total_q quarters."""
    notes, t = [], 0
    for k, p in enumerate(pitches):
        dur = (total_q - len(pitches) + 1) if k == len(pitches) - 1 else 1
        notes.append({"tick": t * PPQ, "dur": dur * PPQ, "pitch": p})
        t += dur
    return notes


def key_progression(key_class, mode, slots, rng):
    if key_class == "K3" and rng.below(2):
        tpl = ["I", "vi", "ii", "V"] if mode == "major" else ["i", "VI", "iio", "V"]
    else:
        tpl = ["I", "IV", "V", "I"] if mode == "major" else ["i", "iv", "V", "i"]
    seq = [tpl[k % len(tpl)] for k in range(slots - 1)]
    return seq + ["I" if mode == "major" else "i"]


def build_key_passage(key_class, cell, bars, seed):
    """Returns (voices [(name, profile, notes)], chords, label construction, expected evidence)."""
    rng = RandomStream(seed)
    total_q = bars * 4
    tonic = cell[0]
    construction = {"key_class": key_class, "bars": bars}
    while True:
        if key_class in ("K1", "K2", "K3"):
            key = (tonic, cell[1])
            mode = key[1]
            scale_mode = mode
            ev = {"construction_key": {"tonic_pc": tonic, "mode": mode}, "acceptable": [{"tonic_pc": tonic, "mode": mode}],
                  "construction_reason": None}
            voices, chords = [], []
            if key_class in ("K1", "K2"):
                n_mel = total_q - pick(rng, [1, 2]) if key_class == "K1" else total_q - 1
                mel = walk(rng, key, n_mel, scale_mode)
                if key_class == "K2":
                    degrees = {SCALES[mode].index((p - tonic) % 12) for p in mel}
                    need = set(range(7)) if bars >= 4 else {0, 2, 4}
                    if not need <= degrees or len(degrees) < 5:
                        continue
                    construction["degrees_present"] = sorted(d + 1 for d in degrees)
                voices.append(("M", "fixture.upper", melody_notes(rng, mel, total_q)))
            if key_class in ("K1", "K3"):
                romans = key_progression(key_class, mode, bars * 2, rng)
                chords, vs = block(rng, key, romans, 2)
                construction["progression"] = romans
                voices += [("C1", "fixture.compass", vs[0]), ("C2", "fixture.compass", vs[1]),
                           ("C3", "fixture.compass", vs[2]), ("Bs", "fixture.lower", vs[3])]
            return voices, chords, construction, ev
        if key_class == "K4":
            mode = cell[1]
            key = (tonic, mode)
            mel = walk(rng, key, total_q - 2, mode)
            romans = (["i", "IV"] if mode == "dorian" else ["I", "bVII"]) * bars
            romans[-1] = romans[0]
            chords, vs = block(rng, key, romans, 2, mode=mode)
            m = melody_notes(rng, mel, total_q)
            acceptable = ([{"tonic_pc": tonic, "mode": "minor"}, {"tonic_pc": (tonic - 2) % 12, "mode": "major"}]
                          if mode == "dorian" else
                          [{"tonic_pc": tonic, "mode": "major"}, {"tonic_pc": (tonic + 5) % 12, "mode": "major"}])
            construction["progression"] = romans
            ev = {"construction_key": {"tonic_pc": tonic, "mode": mode}, "acceptable": acceptable, "construction_reason": None}
            return ([("M", "fixture.upper", m), ("C1", "fixture.compass", vs[0]), ("C2", "fixture.compass", vs[1]),
                     ("C3", "fixture.compass", vs[2]), ("Bs", "fixture.lower", vs[3])], chords, construction, ev)
        if key_class == "K5":
            major = tonic
            minor = (tonic + 9) % 12
            first = major if cell[1] == "major_first" else minor
            others = [(major + d) % 12 for d in SCALES["major"] if (major + d) % 12 not in (major, minor)]
            k = total_q // 4
            pcs = [major] * k + [minor] * k + [pick(rng, others) for _ in range(total_q - 2 * k)]
            pcs.remove(first)
            pcs = [first] + shuffled(rng, pcs)
            notes = [{"tick": q * PPQ, "dur": PPQ, "pitch": 60 + (pc - 60) % 12 + pick(rng, [0, 12]) - 0}
                     for q, pc in enumerate(pcs)]
            notes = [dict(nt, pitch=nt["pitch"] if nt["pitch"] <= 79 else nt["pitch"] - 12) for nt in notes]
            construction.update({"opens_with": cell[1]})
            ev = {"construction_key": None, "construction_reason": "relative_pair",
                  "acceptable": [{"tonic_pc": major, "mode": "major"}, {"tonic_pc": minor, "mode": "minor"}]}
            return [("M", "fixture.upper", notes)], [], construction, ev
        # K6
        total = bars * BAR
        if cell[1] == "pentatonic":
            pcs = [(tonic + d) % 12 for d in (0, 2, 4, 7, 9)]
            share = total // 5
            parts = []
            for pc in pcs:
                pieces = pick(rng, [1, 2])
                parts += [(pc, share // pieces)] * pieces
            parts = shuffled(rng, parts)
            if parts[0][0] == tonic or parts[-1][0] == tonic:
                continue
            acceptable = [{"tonic_pc": t, "mode": m} for t, m in KEYS
                          if set(pcs) <= {(t + d) % 12 for d in SCALES["major" if m == "major" else "natural_minor"]}]
            ev = {"construction_key": None, "construction_reason": "pentatonic", "acceptable": acceptable}
        else:
            pcs = [tonic] + shuffled(rng, [p for p in range(12) if p != tonic])
            parts = [(pc, total // 12) for pc in pcs]
            ev = {"construction_key": None, "construction_reason": "flat_distribution", "acceptable": []}
        notes, t = [], 0
        for pc, dur in parts:
            notes.append({"tick": t, "dur": dur, "pitch": 60 + (pc - 60) % 12})
            t += dur
        construction["control"] = cell[1]
        return [("M", "fixture.upper", notes)], [], construction, ev


# ---------------------------------------------------------------- writers

def note_list(ps, pid, key):
    notes = ps.notes()
    return {"schema": "mg.theory.notes/1", "passage_id": pid, "ppq": PPQ, "meter": [4, 4], "bars": ps.bars,
            "voices": [{"name": ps.voices[v], "rank": v, "profile": ps.profiles[v],
                        "range": list(PROFILES[ps.profiles[v]]), "notes": notes[v]} for v in range(len(ps.voices))],
            "chords": [dict(s[2], tick=s[0] * PPQ, dur=s[1] * PPQ) for s in ps.slots],
            "phrase_ends": list(ps.phrase_ends),
            "key": {"tonic_pc": key[0], "mode": key[1]} if key else None}


def vlq(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(out))


def smf_bytes(doc):
    def chunk(tag, body):
        return tag + len(body).to_bytes(4, "big") + body
    tracks = [vlq(0) + b"\xff\x51\x03\x07\xa1\x20" + vlq(0) + b"\xff\x58\x04\x04\x02\x18\x08" + vlq(0) + b"\xff\x2f\x00"]
    for ch, v in enumerate(doc["voices"]):
        name = v["name"].encode("ascii")
        events = []
        for nt in v["notes"]:
            events.append((nt["tick"] + nt["dur"], 0, bytes([0x80 | ch, nt["pitch"], 0])))
            events.append((nt["tick"], 1, bytes([0x90 | ch, nt["pitch"], 80])))
        events.sort(key=lambda e: (e[0], e[1]))
        body, last = vlq(0) + b"\xff\x03" + vlq(len(name)) + name, 0
        for t, _, data in events:
            body += vlq(t - last) + data
            last = t
        tracks.append(body + vlq(0) + b"\xff\x2f\x00")
    head = chunk(b"MThd", (1).to_bytes(2, "big") + len(tracks).to_bytes(2, "big") + PPQ.to_bytes(2, "big"))
    return head + b"".join(chunk(b"MTrk", t) for t in tracks)


DURATIONS = {1920: "1/1", 1440: "1/2.", 960: "1/2", 720: "1/4.", 480: "1/4", 240: "1/8", 320: "1/4t"}
ROLES = {"U": "LEAD", "S": "LEAD", "M": "LEAD", "L": "BASS", "B": "BASS", "Bs": "BASS"}


def pitch_name(p):
    return NAMES[p % 12] + str(p // 12 - 1)


def mgl_text(doc, key):
    """The MGL plan of a note list, or (None, reason)."""
    bars = doc["bars"]
    by_bar = {}
    for c in doc["chords"]:
        by_bar.setdefault(c["tick"] // BAR, []).append(c)
    harmony = []
    for b in range(bars):
        cs = by_bar.get(b, [])
        if doc["chords"] and (not cs or any(c["dur"] * len(cs) != BAR for c in cs)):
            return None, "harmonic_rhythm_not_expressible"
        harmony.append(" ".join(c["symbol"] for c in cs))
    lines = ["MGL 1", 'COMPOSITION "%s"' % doc["passage_id"]]
    if key:
        lines.append("KEY %s_%s" % (NAMES[key[0]], key[1].upper()))
    lines += ["TEMPO 120", "METER 4/4", "SECTION A %d BARS" % bars]
    if doc["chords"]:
        lines.append("HARMONY main { %s }" % " | ".join(harmony))
    tracks = []
    for v in doc["voices"]:
        items, rhythm, t = [], [], 0
        for nt in v["notes"] + [{"tick": bars * BAR, "dur": 0, "pitch": None}]:
            if nt["tick"] > t:
                if nt["tick"] - t not in DURATIONS:
                    return None, "duration_not_expressible"
                items.append("R")
                rhythm.append(DURATIONS[nt["tick"] - t])
            if nt["pitch"] is None:
                break
            if nt["dur"] not in DURATIONS:
                return None, "duration_not_expressible"
            items.append(pitch_name(nt["pitch"]))
            rhythm.append(DURATIONS[nt["dur"]])
            t = nt["tick"] + nt["dur"]
        lines.append("THEME %s_LINE { MOTIF %s; RHYTHM %s }" % (v["name"].upper(), " ".join(items), " ".join(rhythm)))
        tracks.append("TRACK %s { ROLE %s; THEME %s_LINE }" % (v["name"], ROLES.get(v["name"], "PIANO"),
                                                                v["name"].upper()))
    return "\n".join(lines + tracks) + "\n", None


def emit(pid, split, doc, label, mgl_key):
    """The four files of a passage as {relative path: bytes}."""
    doc = dict(doc, passage_id=pid)
    text, reason = mgl_text(doc, mgl_key)
    label = dict(label, passage_id=pid, split=split,
                 files={"smf": pid + ".mid", "notes": pid + ".notes.json", "mgl": pid + ".mgl" if text else None},
                 mgl_reason=reason)
    out = {pid + ".mid": smf_bytes(doc), pid + ".notes.json": dumps(doc), pid + ".label.json": dumps(label)}
    if text:
        out[pid + ".mgl"] = text.encode("ascii")
    return out


# ---------------------------------------------------------------- splits

def plan_split(split):
    """Every passage of a split in a fixed order: (kind, parameters)."""
    items = []
    per = 240 if split == "test" else 12
    for rule in RULES:
        for positive in (True, False):
            cases = rule_cases(rule, positive)
            for k in range(per):
                case = cases[k % len(cases)]
                texs = CASE_TEXTURES[case]
                tex = texs[(k // len(cases)) % len(texs)]
                keys = [kk for kk in KEYS if kk[1] == "major"] if case == "hn.lt_non_dominant" else KEYS
                if case == "hn.range_on_bound":  # keys where some voice's profile bound is in the collection
                    keys = [kk for kk in keys if any(bounds_in_key(p, kk) for _, p in TEXTURES[tex])]
                items.append(("rule", (case, tex, keys[k % len(keys)])))
    cells = {"K1": KEYS, "K2": KEYS, "K3": KEYS,
             "K4": [(t, m) for t in range(12) for m in ("dorian", "mixolydian")],
             "K5": [(t, m) for t in range(12) for m in ("major_first", "minor_first")],
             "K6": [(t, m) for t in range(12) for m in ("pentatonic", "chromatic")]}
    for cls_ in sorted(cells):
        for bars in ((2, 4, 8) if split == "test" else (4,)):
            for cell in cells[cls_]:
                for variant in range(10 if split == "test" else 1):
                    items.append(("key", (cls_, cell, bars, variant)))
    contra = ["step", "relative", "parallel", "fifth"]
    if split == "test":
        for case in contra:
            for bars in (2, 4, 8):
                for key in KEYS:
                    for variant in range(2):
                        items.append(("contradiction", (case, key, bars, variant)))
    else:
        for k, key in enumerate(KEYS):
            items.append(("contradiction", (contra[k % 4], key, 4, 0)))
    return items


def other_key(case, key):
    t, m = key
    if case == "step":
        return ((t + 2) % 12, m)
    if case == "relative":
        return ((t + 9) % 12, "minor") if m == "major" else ((t + 3) % 12, "major")
    if case == "parallel":
        return (t, "minor" if m == "major" else "major")
    return ((t + 7) % 12, m)


def key_finding(doc, ev, defs):
    """The key.estimate label: all voices, tick 0; scored by `acceptable` (theory-definitions.md 12)."""
    names = [v["name"] for v in doc["voices"]]
    return dict(finding("key.estimate", names, list(range(len(names))), 0, None, ev), definitions_sha256=defs)


def make_item(split, index, kind, params, defs):
    seed = SEED_FAMILY * 10 ** 6 + SEED_OFFSET[split] + index
    base = {"schema": "mg.theory.fixture_label/1", "seed": seed, "kind": kind, "definitions_sha256": defs,
            "derived_from_existing_piece": False, "rejected_draws": 0, "search_restarts": 0,
            "hard_negative": None, "reading_dependent": None, "expected_absent": [], "rules_not_applicable": {}}
    if kind == "rule":
        case, tex, key = params
        ps, plant, expected, rejected, restarts = build_rule_passage(case, tex, key, seed, defs)
        app, na = applicable(ps)
        rule = CASES[case][0]
        for f in expected:
            f["definitions_sha256"] = defs
        pid = "%s-%s-%s-%04d" % (case, tex, key_id(key), index)
        label = dict(base, texture=tex, construction_key={"tonic_pc": key[0], "mode": key[1]}, length_bars=4,
                     construction={"background": {"progression": ps.progression, "rhythm": ps.rhythm,
                                                  "chords": [s[2]["roman"] for s in ps.slots]},
                                   "plant": {"case": case, "rule": rule, "polarity": "positive" if plant.positive
                                             else "hard_negative", "q": plant.q2, "tick": plant.q2 * PPQ,
                                             "bar": bar_beat(plant.q2 * PPQ)[0], "beat": bar_beat(plant.q2 * PPQ)[1],
                                             "voices": [ps.voices[v] for v in (plant.pair or ((plant.voice,)
                                                        if plant.voice is not None else ()))],
                                             "params": plant.params}},
                     expected=expected, hard_negative=plant.hn, reading_dependent=plant.reading,
                     expected_absent=[r for r in app if not (plant.positive and r == rule)],
                     rules_not_applicable=na, rejected_draws=rejected, search_restarts=restarts)
        doc = note_list(ps, pid, key)
        return emit(pid, split, doc, label, key), ("rule/%s/%s" % (rule, "pos" if plant.positive else "neg"))
    if kind == "key":
        cls_, cell, bars, variant = params
        voices, chords, construction, ev = build_key_passage(cls_, cell, bars, seed)
        pid = "key-%s-b%d-k%02d%s-v%d" % (cls_.lower(), bars, cell[0], cell[1][:3], variant)
        doc = {"schema": "mg.theory.notes/1", "passage_id": pid, "ppq": PPQ, "meter": [4, 4], "bars": bars,
               "voices": [{"name": nm, "rank": r, "profile": pr, "range": list(PROFILES[pr]), "notes": ns}
                          for r, (nm, pr, ns) in enumerate(voices)],
               "chords": chords, "phrase_ends": [], "key": None}
        exp = [key_finding(doc, ev, defs)]
        texture = {"K2": "melody", "K5": "line", "K6": "line", "K3": "chords_bass"}.get(cls_, "pop")
        label = dict(base, texture=texture, construction_key=ev["construction_key"], length_bars=bars,
                     construction=dict(construction, cell=list(cell), variant=variant), expected=exp)
        return emit(pid, split, doc, label, None), "key/%s/%d" % (cls_, bars)
    case, key, bars, variant = params
    y = other_key(case, key)
    voices, chords, construction, ev = build_key_passage("K1", key, bars, seed)
    romans = construction["progression"]
    to_major = {v: k for k, v in TO_MINOR.items()}
    mapped = [dict(chord(y, to_major.get(r, r)), tick=c["tick"], dur=c["dur"]) for c, r in zip(chords, romans)]
    pid = "contra-%s-b%d-%s-v%d" % (case, bars, key_id(key), variant)
    doc = {"schema": "mg.theory.notes/1", "passage_id": pid, "ppq": PPQ, "meter": [4, 4], "bars": bars,
           "voices": [{"name": nm, "rank": r, "profile": pr, "range": list(PROFILES[pr]), "notes": ns}
                      for r, (nm, pr, ns) in enumerate(voices)],
           "chords": mapped, "phrase_ends": [], "key": None}
    exp = [key_finding(doc, ev, defs)]
    label = dict(base, texture="pop", construction_key=ev["construction_key"], length_bars=bars,
                 construction={"case": "contradiction." + case, "notes_key": {"tonic_pc": key[0], "mode": key[1]},
                               "chord_map_key": {"tonic_pc": y[0], "mode": y[1]}, "progression": romans,
                               "variant": variant},
                 expected=exp)
    return emit(pid, split, doc, label, y), "contradiction/" + case


WORKERS = 4  # at most 4 helper processes (repository rule)


def _make_chunk(args):
    split, defs, chunk = args
    return [make_item(split, index, kind, params, defs) for index, (kind, params) in chunk]


def generate(split, defs):
    """{relative path under the split: bytes}, {group: [relative paths]}; items are built in up to 4 processes and
    assembled in plan order, so the bytes do not depend on the process count."""
    items = list(enumerate(plan_split(split)))
    chunks = [items[k:k + 64] for k in range(0, len(items), 64)]
    files, groups = {}, {}
    if len(chunks) > 1:
        from concurrent.futures import ProcessPoolExecutor
        with ProcessPoolExecutor(max_workers=WORKERS) as pool:
            results = list(pool.map(_make_chunk, [(split, defs, c) for c in chunks]))
    else:
        results = [_make_chunk((split, defs, c)) for c in chunks]
    for part in results:
        for out, group in part:
            files.update(out)
            groups.setdefault(group, []).extend(sorted(out))
    if split == "dev":
        for pid, (doc, label) in worked_examples(defs).items():
            out = emit(pid, "dev", doc, label, (0, "major") if doc.get("key") else None)
            files.update(out)
            groups.setdefault("worked_example", []).extend(sorted(out))
    return files, groups


def _label_chunk(chunk):
    return label_problems(chunk)


def label_problems_parallel(files):
    paths = sorted(p for p in files if p.endswith(".label.json"))
    chunks = []
    for k in range(0, len(paths), 256):
        part = {}
        for path in paths[k:k + 256]:
            part[path] = files[path]
            notes = path[:-len(".label.json")] + ".notes.json"
            part[notes] = files[notes]
        chunks.append(part)
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(max_workers=WORKERS) as pool:
        return [p for res in pool.map(_label_chunk, chunks) for p in res]


# ---------------------------------------------------------------- worked examples of the definitions (development split)

def worked_examples(defs):
    """The hand-worked examples of theory-definitions.md as passages, labelled with the findings the text states."""
    C = (0, "major")

    def doc(pid, names, lines, profile="example.open", chords=(), ends=(), key=C):
        voices = []
        for r, (name, notes) in enumerate(zip(names, lines)):
            voices.append({"name": name, "rank": r, "profile": profile, "range": list(PROFILES[profile]),
                           "notes": [{"tick": t, "dur": d, "pitch": p} for t, d, p in notes]})
        chs = [dict(chord(key, roman), tick=t, dur=d) for t, d, roman in chords]
        return {"schema": "mg.theory.notes/1", "passage_id": pid, "ppq": PPQ, "meter": [4, 4], "bars": 4,
                "voices": voices, "chords": chs, "phrase_ends": list(ends), "key": {"tonic_pc": 0, "mode": "major"}}

    def two(a, b, d=960):
        return [(k * d, d, p) for k, p in enumerate(a)], [(k * d, d, p) for k, p in enumerate(b)]

    def satb(rows, start=0, d=960, last=None):
        """rows: [(B, T, A, S), ...] one chord per d ticks; returns S, A, T, B note lines."""
        lines = [[], [], [], []]
        for k, row in enumerate(rows):
            dur = last if (last and k == len(rows) - 1) else d
            for v, p in enumerate(reversed(row)):
                lines[v].append((start + k * d, dur, p))
        return lines

    SATB, UL = ["S", "A", "T", "B"], ["U", "L"]
    ex = {}

    def f(rule, voices, tick, sub=None, ev=None):
        names = {"S": 0, "A": 1, "T": 2, "B": 3, "U": 0, "L": 1}
        return dict(finding(rule, voices, [names[v] for v in voices], tick, sub, ev or {}), definitions_sha256=defs)

    ex["we-3a"] = (doc("we-3a", UL, two([74, 76], [67, 69])), [f("vl.parallel_fifths", ["U", "L"], 960)])
    ex["we-3b"] = (doc("we-3b", UL, two([69, 83], [62, 64])), [f("vl.parallel_fifths", ["U", "L"], 960)])
    ex["we-3b-alt"] = (doc("we-3b-alt", UL, two([69, 76], [62, 57])), [])
    ex["we-3c"] = (doc("we-3c", UL, two([67, 69], [60, 76])), [f("vl.parallel_fifths", ["U", "L"], 960)])
    ex["we-3d"] = (doc("we-3d", UL, two([74, 86], [67, 79])), [])
    ex["we-4a"] = (doc("we-4a", UL, two([72, 74], [60, 62])), [f("vl.parallel_octaves_unisons", ["U", "L"], 960)])
    ex["we-4b"] = (doc("we-4b", UL, two([64, 79], [64, 67])), [f("vl.parallel_octaves_unisons", ["U", "L"], 960)])
    ex["we-5a"] = (doc("we-5a", SATB, satb([(48, 55, 60, 64), (55, 59, 62, 67)])),
                   [f("vl.hidden_outer", ["S", "B"], 960, "octave")])
    l5b = satb([(47, 55, 62, 67), (48, 55, 64, 72)])
    l5b[2] = [(0, 1920, 55)]
    ex["we-5b"] = (doc("we-5b", SATB, l5b), [])
    ex["we-6a"] = (doc("we-6a", UL, two([64, 62, 60, 67], [60, 65, 67, 64], 480)),
                   [f("vl.voice_crossing", ["U", "L"], 480, None, {"run": [480, 960]})])
    ex["we-6b"] = (doc("we-6b", UL, two([64, 62, 64, 67], [60, 65, 60, 64], 480)), [])
    ex["we-7a"] = (doc("we-7a", SATB, satb([(48, 55, 60, 76)])),
                   [f("vl.spacing_upper", ["S", "A"], 0, None, {"run": [0, 0]})])
    ex["we-7b"] = (doc("we-7b", SATB, satb([(48, 55, 60, 72)])), [])
    ex["we-7c"] = (doc("we-7c", SATB, satb([(36, 55, 60, 64)])), [])
    ex["we-8a"] = (doc("we-8a", ["U"], [[(1920, 960, 83), (2880, 960, 81), (3840, 960, 59)]], "fixture.upper"),
                   [f("vl.range", ["U"], 1920, "above"), f("vl.range", ["U"], 3840, "below")])
    vi = [(0, 960, "V"), (960, 960, "I")]
    ex["we-9a"] = (doc("we-9a", SATB, satb([(43, 59, 62, 67), (48, 60, 64, 67)]), chords=vi), [])
    l9b = satb([(43, 55, 62, 71), (48, 55, 64, 67)])
    l9b[2] = [(0, 1920, 55)]
    ex["we-9b"] = (doc("we-9b", SATB, l9b, chords=vi), [f("vl.unresolved_leading_tone", ["S"], 0)])
    ex["we-9c"] = (doc("we-9c", SATB, satb([(43, 50, 59, 67), (48, 52, 55, 64)]), chords=vi), [])
    l9d = satb([(43, 59, 62, 67), (48, 60, 64, 67)])
    l9d[2] = [(0, 1440, 59), (1440, 480, 60)]
    ex["we-9d"] = (doc("we-9d", SATB, l9d, chords=vi), [])
    l9e = [list(x) for x in l9b]
    l9e[0] = [(0, 960, 71)]
    ex["we-9e"] = (doc("we-9e", SATB, l9e, chords=vi), [])
    ex["we-9f"] = (doc("we-9f", SATB, satb([(43, 50, 59, 67), (45, 48, 55, 64)]),
                       chords=[(0, 960, "V"), (960, 960, "vi")]), [f("vl.unresolved_leading_tone", ["A"], 0)])
    v7 = [(0, 960, "V7"), (960, 960, "I")]
    ex["we-10a"] = (doc("we-10a", SATB, satb([(43, 53, 59, 62), (48, 52, 60, 64)]), chords=v7), [])
    ex["we-10b"] = (doc("we-10b", SATB, satb([(43, 53, 59, 62), (48, 55, 60, 64)]), chords=v7),
                    [f("vl.unresolved_seventh", ["T"], 0)])
    ex["we-10c"] = (doc("we-10c", SATB, satb([(50, 55, 59, 65), (52, 55, 60, 67)]),
                        chords=[(0, 960, "V7"), (960, 960, "I")]), [])

    def cad(pid, rows, romans, sub, reasons=(), none=None, soprano=None):
        lines = satb(rows, start=960, last=1920)
        if soprano:
            lines[0] = lines[0][:1] + soprano
        chs = [(960, 960, romans[0]), (1920, 1920, romans[1])]
        return (doc(pid, SATB, lines, chords=chs, ends=[1920]),
                [f("cad.type", ["S", "B"], 1920, sub, {"iac_reason": list(reasons), "none_reason": none})])
    ex["we-11a"] = cad("we-11a", [(43, 59, 62, 74), (48, 60, 64, 72)], ["V", "I"], "PAC")
    ex["we-11b"] = (doc("we-11b", SATB, satb([(43, 59, 62, 67), (48, 60, 64, 67)]), chords=vi, ends=[960]),
                    [f("cad.type", ["S", "B"], 960, "IAC", {"iac_reason": ["soprano_not_tonic"], "none_reason": None})])
    ex["we-11c"] = cad("we-11c", [(48, 55, 64, 72), (43, 55, 62, 71)], ["I", "V"], "HC")
    ex["we-11d"] = cad("we-11d", [(41, 57, 60, 65), (48, 55, 60, 64)], ["IV", "I"], "PC")
    ex["we-11e"] = cad("we-11e", [(43, 50, 59, 67), (45, 48, 60, 64)], ["V", "vi"], "DC")
    ex["we-11f"] = cad("we-11f", [(43, 59, 62, 74), (48, 60, 64, 72)], ["V", "I"], "PAC",
                       soprano=[(1920, 480, 74), (2400, 1440, 72)])
    ex["we-11g"] = cad("we-11g", [(48, 55, 64, 72), (43, 53, 62, 71)], ["I", "V7"], "none", none="v7_final")
    out = {}
    for pid, (d, expected) in ex.items():
        found = detect(d)
        if sorted(map(match_key, found)) != sorted(map(match_key, expected)):
            raise RuntimeError("worked example %s: detector %s, text %s" % (pid, [match_key(x) for x in found],
                                                                           [match_key(x) for x in expected]))
        label = {"schema": "mg.theory.fixture_label/1", "seed": None, "kind": "worked_example", "texture":
                 "chorale" if len(d["voices"]) == 4 else "two_voice" if len(d["voices"]) == 2 else "line",
                 "construction_key": {"tonic_pc": 0, "mode": "major"}, "length_bars": 4,
                 "construction": {"source": "%s worked example %s" % (DEFINITIONS, pid[3:])},
                 "expected": expected, "expected_absent": [], "rules_not_applicable": {}, "hard_negative": None,
                 "reading_dependent": None, "rejected_draws": 0, "search_restarts": 0, "definitions_sha256": defs,
                 "derived_from_existing_piece": False}
        out[pid] = (d, label)
    return out


# ---------------------------------------------------------------- manifest and checks

def read_manifest():
    return json.loads((REPO / FIXTURES / "manifest.json").read_text(encoding="utf-8"))


def definitions_sha():
    return sha256((REPO / DEFINITIONS).read_bytes())


def set_hash(entries):
    """sha256 of the sorted lines '<path> <sha256>'."""
    return sha256("".join("%s %s\n" % (p, entries[p]) for p in sorted(entries)).encode("ascii"))


def labels_of(files):
    return [json.loads(b) for p, b in sorted(files.items()) if p.endswith(".label.json")]


def count_problems(labels, split):
    """Counts per rule and polarity, hard negatives per rule, named near misses, key-set size."""
    probs = []
    pos, neg = {r: 0 for r in RULES}, {r: 0 for r in RULES}
    named = set()
    keys = 0
    for lab in labels:
        if lab["kind"] == "rule":
            rule = lab["construction"]["plant"]["rule"]
            if lab["hard_negative"]:
                neg[rule] += 1
                named.add(lab["hard_negative"])
            else:
                pos[rule] += 1
        elif lab["kind"] == "key":
            keys += 1
    minimum = 200 if split == "test" else 1
    for r in RULES:
        if neg[r] == 0:
            probs.append("rule without hard negatives: %s (%s split)" % (r, split))
        elif neg[r] < minimum:
            probs.append("too few hard negatives: %s has %d (%s split, minimum %d)" % (r, neg[r], split, minimum))
        if pos[r] < minimum:
            probs.append("too few positives: %s has %d (%s split, minimum %d)" % (r, pos[r], split, minimum))
    for hn in NAMED_NEAR_MISSES:
        if hn not in named:
            probs.append("named near miss missing: %s (%s split)" % (hn, split))
    if split == "test" and keys != 4320:
        probs.append("key passages: %d, expected 4320" % keys)
    return probs


def label_problems(files):
    """Each label against its construction parameters and against the detector on its own notes."""
    probs = []
    for path in sorted(p for p in files if p.endswith(".label.json")):
        lab = json.loads(files[path])
        pid = lab["passage_id"]
        notes = path[:-len(".label.json")] + ".notes.json"
        if notes not in files:
            probs.append("label without its note list: " + pid)
            continue
        doc = json.loads(files[notes])
        if lab.get("derived_from_existing_piece") is not False:
            probs.append("label claims an existing piece: " + pid)
        if lab["kind"] == "rule":
            plant = lab["construction"]["plant"]
            for f in lab["expected"]:
                if f["rule_id"] != plant["rule"] or f["label_source"] != "construction" or \
                        (f["bar"], f["beat"]) != bar_beat(f["tick"]):
                    probs.append("label disagrees with its construction: " + pid)
            if plant["polarity"] == "positive":
                exp = lab["expected"]
                ok = len(exp) == 1 and (exp[0]["voices"] == plant["voices"] or plant["rule"] in
                                        ("vl.hidden_outer", "cad.type")) and (
                    exp[0]["tick"] == plant["tick"] or plant["rule"] in ("vl.unresolved_leading_tone",
                                                                          "vl.unresolved_seventh"))
                if plant["rule"] in ("vl.unresolved_leading_tone", "vl.unresolved_seventh") and ok:
                    ok = plant["tick"] - 2 * PPQ <= exp[0]["tick"] < plant["tick"]
                if not ok:
                    probs.append("label disagrees with its construction: " + pid)
            elif not lab["hard_negative"] or any(f["rule_id"] != "cad.type" or f["subtype"] != "none" or
                                                 f["evidence"]["none_reason"] != plant["params"].get("none_reason")
                                                 for f in lab["expected"]):
                probs.append("label disagrees with its construction: " + pid)
        if lab["kind"] in ("rule", "worked_example"):
            if sorted(map(match_key, detect(doc))) != sorted(map(match_key, lab["expected"])):
                probs.append("unplanted or missing instance (detector differs from the label): " + pid)
        elif lab["kind"] in ("key", "contradiction"):
            probs += key_label_problems(lab, doc)
    return probs


def key_label_problems(lab, doc):
    pid = lab["passage_id"]
    c = lab["construction"]
    ev = lab["expected"][0]["evidence"]
    durs = [0] * 12
    pcs = set()
    for v in doc["voices"]:
        for nt in v["notes"]:
            durs[nt["pitch"] % 12] += nt["dur"]
            pcs.add(nt["pitch"] % 12)
    bad = []
    k = ev["construction_key"]
    cls_ = c.get("key_class") or "K1"
    if lab["kind"] == "contradiction":
        nk, ck = c["notes_key"], c["chord_map_key"]
        if k != nk or nk == ck:
            bad.append("contradiction keys")
        to_major = {v: kk for kk, v in TO_MINOR.items()}
        want = [chord((ck["tonic_pc"], ck["mode"]), to_major.get(r, r))["pcs"] for r in c["progression"]]
        if [ch["pcs"] for ch in doc["chords"]] != want:
            bad.append("chord map not in the chord-map key")
    if cls_ in ("K1", "K2", "K3"):
        coll = {(k["tonic_pc"] + d) % 12 for d in SCALES[k["mode"]]} | (
            {(k["tonic_pc"] + 10) % 12} if k["mode"] == "minor" else set())
        if not pcs <= coll:
            bad.append("pitch outside the key collection")
        if k not in ev["acceptable"]:
            bad.append("key not acceptable")
    if lab["kind"] == "key" and cls_ in ("K1", "K3", "K4") and doc["chords"][-1]["root_pc"] != k["tonic_pc"]:
        bad.append("final chord not on the tonic")
    if cls_ == "K4":
        coll = {(k["tonic_pc"] + d) % 12 for d in SCALES[k["mode"]]}
        if not pcs <= coll:
            bad.append("pitch outside the mode")
    if cls_ == "K5":
        a, b = ev["acceptable"][0]["tonic_pc"], ev["acceptable"][1]["tonic_pc"]
        if durs[a] != durs[b] or not pcs <= {(a + d) % 12 for d in SCALES["major"]}:
            bad.append("relative pair durations or collection")
    if cls_ == "K6":
        used = [d for d in durs if d]
        if len(set(used)) != 1 or (c["control"] == "chromatic" and len(used) != 12) or \
                (c["control"] == "pentatonic" and len(used) != 5):
            bad.append("control durations")
    return ["key label disagrees with its notes (%s): %s" % (b, pid) for b in bad]


def write_files(root, files):
    for rel, data in files.items():
        p = root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)


def write_manifest():
    defs = definitions_sha()
    old = read_manifest()
    if old["definitions"]["sha256"] != defs:
        raise SystemExit("the definitions changed after the freeze; refusing to write the manifest")
    dev, _ = generate("dev", defs)
    test, groups = generate("test", defs)
    probs = (label_problems(dev) + count_problems(labels_of(dev), "dev") + label_problems_parallel(test)
             + count_problems(labels_of(test), "test"))
    if probs:
        raise SystemExit("refusing to write the manifest: " + "; ".join(probs[:50]))
    target = REPO / FIXTURES / "dev"
    if target.exists():
        for p in target.iterdir():
            p.unlink()
    write_files(target, dev)
    test_hashes = {p: sha256(b) for p, b in test.items()}
    manifest = {
        "schema": "mg.theory.fixture_manifest/1",
        "definitions": old["definitions"],
        "generator": {"path": GENERATOR, "sha256": sha256((REPO / GENERATOR).read_bytes()),
                      "note": "informational; the fixtures are pinned by their own hashes"},
        "seed_family": SEED_FAMILY, "seed_offsets": SEED_OFFSET,
        "counts": {"dev": summary(labels_of(dev)), "test": summary(labels_of(test))},
        "dev": {"committed": True, "files": {"dev/" + p: sha256(b) for p, b in sorted(dev.items())}},
        "test": {"committed": False, "regenerate": "python -I %s theory generate --split test --out DIR" % GENERATOR,
                 "groups": {g: {"files": len(ps), "sha256": set_hash({p: test_hashes[p] for p in ps})}
                            for g, ps in sorted(groups.items())},
                 "set_sha256": set_hash(test_hashes)},
    }
    manifest["dev"]["set_sha256"] = set_hash(manifest["dev"]["files"])
    (REPO / FIXTURES / "manifest.json").write_bytes(
        (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode("ascii"))
    print("manifest written: %d dev files, %d test files" % (len(dev), len(test)))


def summary(labels):
    out = {}
    for lab in labels:
        if lab["kind"] == "rule":
            plant = lab["construction"]["plant"]
            key = "rule/%s/%s/%s" % (plant["rule"], "pos" if plant["polarity"] == "positive" else "neg", plant["case"])
        elif lab["kind"] == "key":
            key = "key/%s/%d" % (lab["construction"]["key_class"], lab["length_bars"])
        else:
            key = lab["kind"] + ("/" + lab["construction"]["case"] if lab["kind"] == "contradiction" else "")
        out[key] = out.get(key, 0) + 1
    return out


def check(dev_dir, manifest, defs, regenerate=True):
    """All findings of the manifest check (empty = pass)."""
    probs = []
    if manifest["definitions"]["sha256"] != defs:
        probs.append("definitions sha256 differs from the manifest (the frozen spec changed)")
    committed = {p.name: p.read_bytes() for p in sorted(dev_dir.iterdir())} if dev_dir.exists() else {}
    listed = {p[len("dev/"):]: h for p, h in manifest["dev"]["files"].items()}
    for name in sorted(set(committed) | set(listed)):
        if name not in listed:
            probs.append("unlisted fixture file: dev/" + name)
        elif name not in committed:
            probs.append("missing fixture file: dev/" + name)
        elif sha256(committed[name]) != listed[name]:
            probs.append("fixture file changed: dev/" + name)
    if set_hash(manifest["dev"]["files"]) != manifest["dev"]["set_sha256"]:
        probs.append("dev set hash differs from the manifest")
    probs += label_problems(committed)
    probs += count_problems(labels_of(committed), "dev")
    if regenerate:
        dev, _ = generate("dev", defs)
        for name in sorted(set(dev) | set(committed)):
            if dev.get(name) != committed.get(name):
                probs.append("dev file differs from its regeneration: dev/" + name)
        test, groups = generate("test", defs)
        hashes = {p: sha256(b) for p, b in test.items()}
        for g, ps in sorted(groups.items()):
            want = manifest["test"]["groups"].get(g)
            if want is None or want["sha256"] != set_hash({p: hashes[p] for p in ps}) or want["files"] != len(ps):
                probs.append("test group differs from the manifest: " + g)
        for g in sorted(set(manifest["test"]["groups"]) - set(groups)):
            probs.append("test group missing: " + g)
        if set_hash(hashes) != manifest["test"]["set_sha256"]:
            probs.append("test set hash differs from the manifest")
        probs += label_problems_parallel(test)
        probs += count_problems(labels_of(test), "test")
    return probs


def self_test_check(defs):
    """Plant each defect in a copy of the development split and require the check to report it."""
    import tempfile
    manifest = read_manifest()
    src = REPO / FIXTURES / "dev"
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        def fresh():
            d = Path(tmp) / "dev"
            if d.exists():
                for p in d.iterdir():
                    p.unlink()
            d.mkdir(exist_ok=True)
            for p in src.iterdir():
                (d / p.name).write_bytes(p.read_bytes())
            return d

        def expect(name, mutate, needle, man=None):
            d = fresh()
            m = json.loads(json.dumps(man or manifest))
            mutate(d, m)
            got = check(d, m, defs, regenerate=False)
            if not any(needle in g for g in got):
                failures.append("self-test %s: expected '%s', got %s" % (name, needle, got[:3]))

        def first(d, pattern):
            return sorted(d.glob(pattern))[0]

        def relabel(path, change):
            lab = json.loads(path.read_bytes())
            change(lab)
            path.write_bytes(dumps(lab))

        def move_label(d, m):
            p = first(d, "pf.step-*.label.json")
            relabel(p, lambda lab: lab["expected"][0].update(tick=lab["expected"][0]["tick"] + 480,
                                                            beat=lab["expected"][0]["beat"] + 1))
            m["dev"]["files"]["dev/" + p.name] = sha256(p.read_bytes())
        expect("moved label", move_label, "label disagrees with its construction")

        def drop_negatives(d, m):
            for p in d.glob("*.label.json"):
                lab = json.loads(p.read_bytes())
                if lab["kind"] == "rule" and lab["construction"]["plant"]["rule"] == "vl.range" and lab["hard_negative"]:
                    p.unlink()
        expect("rule without hard negatives", drop_negatives, "rule without hard negatives: vl.range")

        def change_byte(d, m):
            p = first(d, "*.mid")
            b = bytearray(p.read_bytes())
            b[-5] ^= 1
            p.write_bytes(bytes(b))
        expect("changed fixture byte", change_byte, "fixture file changed: dev/")
        expect("unlisted file", lambda d, m: (d / "extra.label.json").write_bytes(
            (d / first(d, "pf.step-*.label.json").name).read_bytes()), "unlisted fixture file: dev/extra.label.json")

        def wrong_key(d, m):
            p = first(d, "key-k1-*.label.json")
            relabel(p, lambda lab: lab["expected"][0]["evidence"].update(
                construction_key={"tonic_pc": (lab["expected"][0]["evidence"]["construction_key"]["tonic_pc"] + 1) % 12,
                                  "mode": lab["expected"][0]["evidence"]["construction_key"]["mode"]}))
        expect("key label in a wrong key", wrong_key, "key label disagrees with its notes")

        def unplanted(d, m):
            p = first(d, "hn.contrary_fifths-two_voice-*.notes.json")
            doc = json.loads(p.read_bytes())
            doc["voices"][1]["notes"] = [dict(nt, pitch=nt["pitch"]) for nt in doc["voices"][0]["notes"]]
            doc["voices"][1]["notes"] = [dict(nt, pitch=nt["pitch"] - 12) for nt in doc["voices"][1]["notes"]]
            p.write_bytes(dumps(doc))
        expect("unplanted instance", unplanted, "unplanted or missing instance")
        expect("definitions changed", lambda d, m: None, "definitions sha256 differs",
               man=dict(manifest, definitions={"path": DEFINITIONS, "sha256": "0" * 64}))
    return failures


# ---------------------------------------------------------------- definitions check

SECTIONS = RULES + ["key.estimate"]


def definitions_problems(text, manifest_sha, actual_sha):
    probs = []
    if actual_sha != manifest_sha:
        probs.append("definitions sha256 %s differs from the manifest %s (the frozen spec changed)" %
                     (actual_sha, manifest_sha))
    parts = text.split("\n## ")
    for rid in SECTIONS:
        sec = next((p for p in parts if p.split("\n", 1)[0].find("`%s`" % rid) >= 0), None)
        if sec is None:
            probs.append("rule section missing: " + rid)
            continue
        src = next((ln for ln in sec.split("\n\n") if ln.startswith("**Sources.**")), "")
        if "[" not in src or "]" not in src:
            probs.append("rule without a cited source: " + rid)
        if "**Worked example" not in sec:
            probs.append("rule without a worked example: " + rid)
    x = [3, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1]
    kk, tp = pearson_scores(x, KK), pearson_scores(x, TEMPERLEY)
    am = [0] * 12
    for pc in (9, 11, 0, 2, 4, 5, 7):
        am[pc] += 1
    am[9] += 2
    tm = pearson_scores(am, TEMPERLEY)
    tc = pearson_scores([1] + [0] * 11, TEMPERLEY)  # 12c: only C
    gx = [0] * 12
    for pc in (9, 11, 0, 2, 4, 6):
        gx[pc] += 1
    gx[7] += 3
    tg = pearson_scores(gx, KK)  # 12d: G major scale, final G for 2 beats
    want = ["%.4f" % kk[0][0], "%.4f" % kk[1][0], "%.4f" % (kk[0][0] - kk[1][0]), "%.4f" % tp[0][0],
            "%.4f" % tp[1][0], "%.4f" % tm[0][0], "%.4f" % tm[1][0], "%.4f" % tc[0][0], "%.4f" % tg[0][0],
            "%.4f" % tg[1][0]]
    if ((kk[0][1:], kk[1][1:]) != ((0, "major"), (9, "minor")) or abs(tm[1][0] - tm[2][0]) > 1e-9
            or tc[0][1:] != (0, "major") or tc[1][1:] != (0, "minor") or abs(tc[0][0] - tc[1][0]) > 1e-9
            or (tg[0][1:], tg[1][1:]) != ((7, "major"), (4, "minor"))):
        probs.append("key worked example: recomputed keys differ from the text")
    key_sec = next((p for p in parts if "`key.estimate`" in p.split("\n", 1)[0]), "")
    for w in want:
        if w not in key_sec:
            probs.append("key worked example: value %s not in the text" % w)
    return probs


def check_definitions(self_test):
    manifest = read_manifest()
    data = (REPO / DEFINITIONS).read_bytes()
    text = data.decode("utf-8")
    probs = definitions_problems(text, manifest["definitions"]["sha256"], sha256(data))
    if self_test:
        cases = [("one changed byte", data[:-2] + bytes([data[-2] ^ 1]) + data[-1:], "differs from the manifest"),
                 ("removed source", text.replace("**Sources.** [Huron2001] Part I \"Chord Spacing Rule\"",
                                                 "**Notes.** Chord Spacing Rule").encode("utf-8"),
                  "rule without a cited source: vl.spacing_upper"),
                 ("removed worked example", text.replace("**Worked example 8a.**", "**Example 8a.**").encode("utf-8"),
                  "rule without a worked example: vl.range")]
        for name, mutated, needle in cases:
            got = definitions_problems(mutated.decode("utf-8", "replace"), manifest["definitions"]["sha256"],
                                       sha256(mutated))
            if not any(needle in g for g in got):
                probs.append("self-test %s: expected '%s', got %s" % (name, needle, got))
    for p in probs:
        print("FAIL " + p)
    if probs:
        print("theory definitions frozen: FAIL (%d)" % len(probs))
        return 1
    print("theory definitions frozen: OK (%s)" % sha256(data))
    return 0


# ---------------------------------------------------------------- version 2 (MG-874)
# Definitions version 2 is a delta on the frozen version 1 (theory-definitions-v2.md, change log C1-C13). The version 2
# fixture set is built from the committed version 1 development files (read only) plus the new passages below.

V2_DEFINITIONS = "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md"
V2_FIXTURES = "tests/r6/theory/fixtures-v2"
V1_DEFINITIONS_SHA = "c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8"
V1_MANIFEST_SHA = "970ddce905b75e92d78b0433014241fe49676b4934d6c3542c6f7d80776df1b5"
DISPOSITIONS = "docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md"
CHANGES = ["C%d" % i for i in range(1, 14)]
V2_RULES = RULES + ["vl.dim_to_perfect_fifth"]
VL_FAMILY = [r for r in RULES if r.startswith("vl.")]
NA_ORDER = ["no_upper_pair", "no_chord_map", "no_key", "no_phrase_end"]
# every finding deferred to MG-874 (MG-725 red team numbers, then the feature-level ids) needs a version 2 row
DEFERRED = ["MG-725 #3", "MG-725 #4", "MG-725 #5", "MG-725 #10", "MG-725 #11", "MG-725 #13", "MG-725 #18",
            "MG-725 #22", "MG-742 B1", "MG-742 M4", "MG-742 P-RD1", "MG-753 M5", "MG-753 m1", "MG-753 m3a",
            "MG-728 B4", "MG-728 M2"]


def not_applicable(doc, rules):
    """V1: rule-level not-applicable reasons, the first of NA_ORDER that applies."""
    out = {}
    for r in rules:
        reasons = []
        if r == "vl.spacing_upper" and len(doc["voices"]) < 3:
            reasons.append("no_upper_pair")
        if r in ("vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"):
            if not doc.get("chords"):
                reasons.append("no_chord_map")
            if not doc.get("key"):
                reasons.append("no_key")
        if r == "cad.type" and not doc.get("phrase_ends"):
            reasons.append("no_phrase_end")
        if reasons:
            out[r] = sorted(reasons, key=NA_ORDER.index)[0]
    return out


def family(pid):
    section = int("".join(ch for ch in pid.split("-")[1] if ch.isdigit()))
    return VL_FAMILY if 3 <= section <= 10 else ["cad.type"] if section == 11 else ["key.estimate"]


def v2_label(lab, base_bytes, defs2, changes):
    out = dict(lab, schema="mg.theory.fixture_label/2", definitions_version=2, definitions_sha256=defs2,
               base_label_sha256=sha256(base_bytes), changes=changes,
               files={"notes": lab["files"]["notes"], "mgl": None, "smf": None},
               base_files={k: (FIXTURES + "/dev/" + v if v else None) for k, v in lab["files"].items()})
    out["expected"] = [dict(f, definitions_sha256=defs2) for f in lab["expected"]]
    return out


# Amendment A1 (MG-882, theory-definitions-v2-amendment-1.md): version 2 verdicts that the C2 relabel left at the
# version 1 verdict (protocol rows B1 and B2). Per passage: rule, then (voices, tick, severity, pitch) per finding;
# pitch is the persistence in ticks for a crossing and the tendency tone for the leading tone or seventh (resolution
# None: never reached within the window).
V2_AMENDMENT = "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-1.md"
# Amendment A2 (MG-887, theory-definitions-v2-amendment-2.md): TD 9 step 4 tests the step-3 r, so these two A1 rows
# have no finding; their labels are the C2 relabel plus A2.
V2_AMENDMENT_2 = "docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md"
V2_AMENDMENTS = {"A1": V2_AMENDMENT, "A2": V2_AMENDMENT_2}
LABEL_FIXES_A2 = {"hn.seventh_held_chord_tone-chorale-k00maj-0180", "hn.seventh_held_chord_tone-chorale-k01min-0183"}
CROSS, LT, S7 = "vl.voice_crossing", "vl.unresolved_leading_tone", "vl.unresolved_seventh"
LABEL_FIXES_A1 = {
    "we-3c": (CROSS, [("U L", 960, "warning", 960)]),
    "we-6b": (CROSS, [("U L", 480, "warning", 480)]),
    "hn.crossing_one_onset-chorale-k01min-0087": (CROSS, [("A T", 960, "warning", 960)]),
    "hn.crossing_one_onset-chorale-k04min-0093": (CROSS, [("S A", 6720, "warning", 960)]),
    "hn.crossing_one_onset-two_voice-k00maj-0084": (CROSS, [("U L", 2400, "warning", 480)]),
    "hn.crossing_one_onset-two_voice-k03maj-0090": (CROSS, [("U L", 960, "warning", 480)]),
    "cd.pac_appoggiatura-pop-k04min-0201": (LT, [("M", 960, "info", 75), ("M", 4800, "info", 75)]),
    "hn.cadence_v_departure-pop-k03maj-0210": (LT, [("M", 4800, "info", 62)]),
    "hn.contrary_octaves-pop-k03min-0043": (LT, [("M", 2880, "info", 74)]),
    "hn.hidden_inner-pop-k05min-0071": (LT, [("M", 2880, "info", 64)]),
    "hn.hidden_upper_step-pop-k03maj-0066": (LT, [("M", 2880, "info", 74), ("M", 5760, "info", 74)]),
    "hn.lt_line_ends-pop-k02maj-0160": (LT, [("M", 5760, "info", 73)]),
    "hn.lt_non_dominant-pop-k07maj-0163": (LT, [("M", 5760, "info", 78)]),
    "hn.range_on_bound-chorale-k03min-0139": (LT, [("A", 4800, "warning", 74)]),
    "hn.seventh_held_chord_tone-chorale-k00maj-0180": (LT, [("T", 3840, "warning", 59)]),
    "hn.seventh_held_chord_tone-chorale-k01min-0183": (LT, [("A", 960, "warning", 60)]),
    "hn.seventh_held_chord_tone-chorale-k03maj-0186": (LT, [("S", 3840, "warning", 74)]),
    "hn.spacing_bass_pair-pop-k05min-0119": (LT, [("M", 5760, "info", 76)]),
    "hn.spacing_exact_octave-pop-k03maj-0114": (LT, [("M", 960, "info", 74), ("M", 5760, "info", 74)]),
    "hn.spacing_exact_octave-pop-k05maj-0118": (LT, [("M", 2880, "info", 76)]),
    "hn.seventh_held_chord_tone-chorale-k04min-0189": (S7, [("A", 2880, "warning", 69)]),
}


def apply_a1(out, doc, defs2):
    """Amendment A1: add the version 2 findings of LABEL_FIXES_A1 to a relabelled label."""
    rule, rows = LABEL_FIXES_A1[out["passage_id"]]
    names = [v["name"] for v in doc["voices"]]
    for voices, tick, severity, pitch in rows:
        vs = voices.split()
        if rule == CROSS:
            ev = {"persistence_ticks": pitch}
        else:
            ev = {"seventh" if rule == S7 else "leading_tone": pitch, "resolution": None, "key": doc["key"]}
        f = finding(rule, vs, [names.index(v) for v in vs], tick, None, ev, defs=defs2)
        f["severity"] = severity
        out["expected"].append(f)
    out["expected_absent"] = [r for r in out["expected_absent"] if r != rule]
    out["changes"] = out["changes"] + ["A1"]


def relabelled(defs2):
    """C2-C4: the 31 worked examples, the 108 hard negatives and the two cd.pac_appoggiatura passages."""
    src = REPO / FIXTURES / "dev"
    files = {}
    for p in sorted(src.glob("*.label.json")):
        base = p.read_bytes()
        lab = json.loads(base)
        pid = lab["passage_id"]
        case = lab["kind"] == "rule" and lab["construction"]["plant"]["case"]
        if not (lab["kind"] == "worked_example" or lab["hard_negative"] or case == "cd.pac_appoggiatura"):
            continue
        notes_name = lab["files"]["notes"]
        notes = (src / notes_name).read_bytes()
        if lab["kind"] == "worked_example":
            doc = json.loads(notes)
            if pid == "we-10c":  # C3: the bass the lowest voice sounds at each span onset
                low = doc["voices"][-1]["notes"]
                for ch in doc["chords"]:
                    ch["bass_pc"] = next(n["pitch"] for n in low if n["tick"] <= ch["tick"] < n["tick"] + n["dur"]) % 12
                    ch["symbol"] = ch["symbol"].split("/")[0] + "/" + NAMES[ch["bass_pc"]]
                notes = dumps(doc)
            out = v2_label(lab, base, defs2, ["C1", "C2"] + (["C3"] if pid == "we-10c" else []))
            found = {f["rule_id"] for f in lab["expected"]}
            out["expected_absent"] = [r for r in family(pid) if r not in found]
            out["rules_not_applicable"] = not_applicable(doc, RULES)
        elif lab["hard_negative"]:
            out = v2_label(lab, base, defs2, ["C2"])
            found = {f["rule_id"] for f in lab["expected"]}
            out["expected_absent"] = [r for r in lab["expected_absent"] if r not in found]
        else:
            out = v2_label(lab, base, defs2, ["C4"])
            out["case_v2"] = "cd.pac_chord_tone_top"
        if pid in LABEL_FIXES_A2:
            out["changes"] = out["changes"] + ["A2"]
        elif pid in LABEL_FIXES_A1:
            apply_a1(out, json.loads(notes), defs2)
        files["dev/" + notes_name] = notes
        files["dev/" + pid + ".label.json"] = dumps(out)
    return files


C_MAJOR = (0, "major")
SATB = ["S", "A", "T", "B"]


def block_lines(rows, starts):
    """rows: one (S, A, T, B) tuple per chord onset in `starts` (last row lasts to the end of bar 2); a pitch of None
    continues the previous note; returns the four note lines."""
    ends = list(starts[1:]) + [2 * BAR]
    lines = [[] for _ in rows[0]]
    for row, t, e in zip(rows, starts, ends):
        for v, p in enumerate(row):
            if p is None:
                n = lines[v][-1]
                lines[v][-1] = (n[0], e - n[0], n[2])
            else:
                lines[v].append((t, e - t, p))
    return lines


# New passages (V4-V12): names, note lines [(tick, dur, pitch)], chord spans (tick, dur, roman[, bass]), phrase ends,
# scored rules, expected findings (rule, voices, tick, subtype, evidence), hard-negative name, changes, texture.
NEW_PASSAGES = {
    "cd.pac_appoggiatura_nct": dict(
        names=SATB, lines=[[(0, 960, 72), (960, 960, 71), (1920, 240, 74), (2160, 1680, 72)],
                           [(0, 960, 64), (960, 960, 62), (1920, 1920, 64)],
                           [(0, 960, 55), (960, 960, 55), (1920, 1920, 55)],
                           [(0, 960, 48), (960, 960, 43), (1920, 1920, 48)]],
        chords=[(0, 960, "I"), (960, 960, "V"), (1920, 1920, "I")], ends=[1920],
        scored=["cad.type", "vl.unresolved_leading_tone"],
        expected=[("cad.type", ["S", "B"], 1920, "PAC", {"iac_reason": [], "none_reason": None, "top": 72})],
        hn=None, changes=["C4", "C8"], texture="chorale"),
    "lt.tied_into_i": dict(
        names=SATB, lines=block_lines([(71, 64, 55, 52), (None, 62, 55, 43), (67, 64, 55, 48)], [0, 960, 1920]),
        chords=[(0, 960, "iii"), (960, 960, "V"), (1920, 1920, "I")], ends=[],
        scored=["vl.unresolved_leading_tone"],
        expected=[("vl.unresolved_leading_tone", ["S"], 0, None, {"leading_tone": 71, "resolution": 67})],
        hn=None, changes=["C5"], texture="chorale"),
    "sv.prepared_unresolved": dict(
        names=SATB, lines=block_lines([(74, 65, 57, 50), (None, None, 55, 43), (72, 67, 55, 48)], [0, 960, 1920]),
        chords=[(0, 960, "ii"), (960, 960, "V7"), (1920, 1920, "I")], ends=[],
        scored=["vl.unresolved_seventh"],
        expected=[("vl.unresolved_seventh", ["A"], 0, None, {"seventh": 65, "resolution": 67})],
        hn=None, changes=["C5"], texture="chorale"),
    "sv.prepared_resolved": dict(
        names=SATB, lines=block_lines([(74, 65, 57, 50), (None, None, 55, 43), (72, 64, 55, 48)], [0, 960, 1920]),
        chords=[(0, 960, "ii"), (960, 960, "V7"), (1920, 1920, "I")], ends=[],
        scored=["vl.unresolved_seventh"], expected=[], hn=None, changes=["C5"], texture="chorale"),
    "vc.crossed_whole": dict(
        names=["U", "L"], lines=[[(0, 960, 72), (960, 960, 71), (1920, 1920, 64)],
                                 [(0, 960, 60), (960, 960, 62), (1920, 1920, 67)]],
        chords=[], ends=[], scored=["vl.voice_crossing"],
        expected=[("vl.voice_crossing", ["U", "L"], 1920, None, {"persistence_ticks": 1920})],
        hn=None, changes=["C6"], texture="two_voice"),
    "vc.crossed_restruck": dict(
        names=["U", "L"], lines=[[(0, 960, 72), (960, 960, 71)] + [(1920 + 480 * k, 480, 64) for k in range(4)],
                                 [(0, 960, 60), (960, 960, 62)] + [(1920 + 480 * k, 480, 67) for k in range(4)]],
        chords=[], ends=[], scored=["vl.voice_crossing"],
        expected=[("vl.voice_crossing", ["U", "L"], 1920, None, {"persistence_ticks": 1920})],
        hn=None, changes=["C6"], texture="two_voice"),
    "hn.lt_retardation": dict(
        names=SATB, lines=[[(0, 960, 74), (960, 1200, 71), (2160, 1680, 72)],
                           [(0, 1920, 67), (1920, 1920, 67)], [(0, 1920, 62), (1920, 1920, 64)],
                           [(0, 1920, 43), (1920, 1920, 48)]],
        chords=[(0, 1920, "V"), (1920, 1920, "I")], ends=[], scored=["vl.unresolved_leading_tone"], expected=[],
        hn="hn.lt_retardation", changes=["C8"], texture="chorale"),
    "hn.seventh_suspended": dict(
        names=SATB, lines=[[(0, 1920, 71), (1920, 1920, 72)], [(0, 2160, 65), (2160, 1680, 64)],
                           [(0, 1920, 62), (1920, 1920, 60)], [(0, 1920, 43), (1920, 1920, 48)]],
        chords=[(0, 1920, "V7"), (1920, 1920, "I")], ends=[],
        scored=["vl.unresolved_seventh", "vl.unresolved_leading_tone"], expected=[],
        hn="hn.seventh_suspended", changes=["C8"], texture="chorale"),
    "lt.passing_away": dict(
        names=SATB, lines=[[(0, 960, 71), (960, 960, 69), (1920, 1920, 67)],
                           [(0, 1920, 62), (1920, 1920, 64)], [(0, 1920, 55), (1920, 1920, 52)],
                           [(0, 1920, 43), (1920, 1920, 48)]],
        chords=[(0, 1920, "V"), (1920, 1920, "I")], ends=[], scored=["vl.unresolved_leading_tone"],
        expected=[("vl.unresolved_leading_tone", ["S"], 0, None, {"leading_tone": 71, "resolution": None})],
        hn=None, changes=["C8"], texture="chorale"),
    "cd.top_rest": dict(
        names=SATB, lines=[[(0, 960, 72), (960, 480, 71)], [(0, 960, 64), (960, 960, 62), (1920, 1920, 64)],
                           [(0, 960, 55), (960, 960, 55), (1920, 1920, 55)],
                           [(0, 960, 48), (960, 960, 43), (1920, 1920, 48)]],
        chords=[(0, 960, "I"), (960, 960, "V"), (1920, 1920, "I")], ends=[1920],
        scored=["cad.type", "vl.unresolved_leading_tone"],
        expected=[("cad.type", ["S", "B"], 1920, "IAC", {"iac_reason": ["no_top"], "none_reason": None, "top": None})],
        hn=None, changes=["C9"], texture="chorale"),
    "pf.crossed_pop": dict(
        names=["M", "C1", "C2", "C3", "Bs"],
        lines=[[(0, 960, 69), (960, 960, 79), (1920, 1920, 76)],
               [(0, 960, 60), (960, 960, 67), (1920, 1920, 67)],
               [(0, 960, 53), (960, 240, 74), (1200, 720, 62), (1920, 1920, 64)],
               [(0, 960, 45), (960, 960, 62), (1920, 1920, 60)],
               [(0, 960, 41), (960, 960, 43), (1920, 1920, 36)]],
        chords=[(0, 960, "IV"), (960, 960, "V"), (1920, 1920, "I")], ends=[],
        scored=["vl.parallel_fifths", "vl.voice_crossing"],
        expected=[("vl.parallel_fifths", ["C1", "C2"], 960, None, {"intervals_semitones": [7, -7]})],
        hn=None, changes=["C7", "C10"], texture="pop"),
    "pf.beat_2_5": dict(
        names=["U", "L"], lines=[[(0, 480, 72), (480, 240, 74), (720, 240, 76), (960, 960, 77), (1920, 1920, 76)],
                                 [(0, 480, 60), (480, 240, 67), (720, 240, 69), (960, 960, 62), (1920, 1920, 60)]],
        chords=[(0, 3840, "I")], ends=[], scored=["vl.parallel_fifths"],
        expected=[("vl.parallel_fifths", ["U", "L"], 720, None, {"intervals_semitones": [7, 7]})],
        hn=None, changes=["C10"], texture="two_voice"),
    "hn.fifths_ornamented": dict(
        names=["U", "L"], lines=[[(0, 480, 74), (480, 480, 76), (960, 960, 77), (1920, 1920, 76)],
                                 [(0, 240, 67), (240, 240, 65), (480, 480, 69), (960, 960, 62), (1920, 1920, 60)]],
        chords=[], ends=[], scored=["vl.parallel_fifths"], expected=[], hn="hn.fifths_ornamented",
        changes=["C10"], texture="two_voice"),
    "multi.octaves_and_fifths": dict(
        names=SATB, lines=block_lines([(72, 67, 60, 48), (74, 72, 65, 50), (71, 67, 62, 43), (72, 64, 60, 48)],
                                      [0, 960, 1920, 2880]),
        chords=[(0, 960, "I"), (960, 960, "ii"), (1920, 960, "V"), (2880, 960, "I")], ends=[],
        scored=["vl.parallel_fifths", "vl.parallel_octaves_unisons"],
        expected=[("vl.parallel_octaves_unisons", ["S", "B"], 960, None, {"intervals_semitones": [24, 24]}),
                  ("vl.parallel_fifths", ["A", "T"], 960, None, {"intervals_semitones": [7, 7]})],
        hn=None, changes=["C10"], texture="chorale"),
    "dp.similar": dict(
        names=["U", "L"], lines=[[(0, 960, 77), (960, 960, 79), (1920, 1920, 76)],
                                 [(0, 960, 71), (960, 960, 72), (1920, 1920, 72)]],
        chords=[], ends=[], scored=["vl.dim_to_perfect_fifth"],
        expected=[("vl.dim_to_perfect_fifth", ["U", "L"], 960, None, {"intervals_semitones": [6, 7]})],
        hn=None, changes=["C11"], texture="two_voice"),
    "hn.dp_contrary": dict(
        names=["U", "L"], lines=[[(0, 960, 77), (960, 960, 79), (1920, 1920, 76)],
                                 [(0, 960, 71), (960, 960, 60), (1920, 1920, 60)]],
        chords=[], ends=[], scored=["vl.dim_to_perfect_fifth"], expected=[], hn="hn.dp_contrary",
        changes=["C11"], texture="two_voice"),
    "sp.rest_in_run": dict(
        names=SATB, lines=[[(0, 3840, 79)], [(0, 960, 64), (1920, 1920, 64)], [(0, 3840, 55)], [(0, 3840, 48)]],
        chords=[(0, 3840, "I")], ends=[], scored=["vl.spacing_upper"],
        expected=[("vl.spacing_upper", ["S", "A"], 0, None, {"run": [0, 1920]})],
        hn=None, changes=["C12"], texture="chorale"),
}
SEVERITY_V2 = {"cad.type": "info"}


def new_passage(pid, spec, defs2):
    voices = [{"name": n, "rank": r, "profile": "example.open", "range": list(PROFILES["example.open"]),
               "notes": [{"tick": t, "dur": d, "pitch": p} for t, d, p in line]}
              for r, (n, line) in enumerate(zip(spec["names"], spec["lines"]))]
    chs = [dict(chord(C_MAJOR, c[2], c[3] if len(c) > 3 else "root"), tick=c[0], dur=c[1]) for c in spec["chords"]]
    doc = {"schema": "mg.theory.notes/1", "passage_id": pid, "ppq": PPQ, "meter": [4, 4], "bars": 2,
           "voices": voices, "chords": chs, "phrase_ends": spec["ends"], "key": {"tonic_pc": 0, "mode": "major"}}
    index = {n: i for i, n in enumerate(spec["names"])}
    expected = []
    for rule, vs, tick, sub, ev in spec["expected"]:
        f = finding(rule, vs, [index[v] for v in vs], tick, sub, dict(ev, key={"tonic_pc": 0, "mode": "major"}),
                    defs=defs2)
        f["severity"] = SEVERITY_V2.get(rule, "warning")
        expected.append(f)
    found = {f["rule_id"] for f in expected}
    label = {"schema": "mg.theory.fixture_label/2", "definitions_version": 2, "definitions_sha256": defs2,
             "passage_id": pid, "kind": "rule", "split": "dev", "texture": spec["texture"], "length_bars": 2,
             "construction_key": {"tonic_pc": 0, "mode": "major"}, "seed": None, "derived_from_existing_piece": False,
             "construction": {"source": V2_DEFINITIONS, "changes": spec["changes"]}, "changes": spec["changes"],
             "hard_negative": spec["hn"], "scored_rules": spec["scored"], "expected": expected,
             "expected_absent": [r for r in spec["scored"] if r not in found],
             "rules_not_applicable": not_applicable(doc, V2_RULES),
             "files": {"notes": pid + ".notes.json", "mgl": None, "smf": None}}
    return {"dev/%s.notes.json" % pid: dumps(doc), "dev/%s.label.json" % pid: dumps(label)}


def build_v2():
    """Every version 2 fixture file (relative to V2_FIXTURES), the manifest included, from committed inputs only."""
    defs2 = sha256((REPO / V2_DEFINITIONS).read_bytes())
    files = relabelled(defs2)
    for pid, spec in NEW_PASSAGES.items():
        files.update(new_passage(pid, spec, defs2))
    hashes = {p: sha256(b) for p, b in sorted(files.items())}
    labels = [json.loads(b) for p, b in files.items() if p.endswith(".label.json")]
    manifest = {"schema": "mg.theory.fixture_manifest/2",
                "definitions": {"v1": {"path": DEFINITIONS, "sha256": V1_DEFINITIONS_SHA},
                                "v2": {"path": V2_DEFINITIONS, "sha256": defs2}},
                "amendments": {a: {"path": path, "sha256": sha256((REPO / path).read_bytes())}
                               for a, path in V2_AMENDMENTS.items()},
                "base_manifest_sha256": V1_MANIFEST_SHA,
                "generator": {"path": GENERATOR, "action": "theory write-v2"},
                "files": hashes, "set_sha256": set_hash(hashes),
                "counts": {"labels": len(labels), "notes": sum(p.endswith(".notes.json") for p in files),
                           "relabelled": sum("base_label_sha256" in lab for lab in labels),
                           "notes_corrected": 1, "new_passages": len(NEW_PASSAGES)}}
    files["manifest.json"] = (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode("ascii")
    return files


def write_v2():
    target = REPO / V2_FIXTURES
    if target.exists():
        for p in sorted(target.rglob("*"), reverse=True):
            p.unlink() if p.is_file() else p.rmdir()
    files = build_v2()
    write_files(target, files)
    print("wrote %d files under %s" % (len(files), V2_FIXTURES))


def change_log(text):
    """{C id: section} from the change-log table of the version 2 definitions."""
    out = {}
    for line in text.split("\n"):
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 5 and cells[0] in CHANGES:
            out[cells[0]] = cells[2]
    return out


def label_invariants(path, lab):
    probs = []
    rules = {f["rule_id"] for f in lab["expected"]}
    both = rules & set(lab["expected_absent"])
    if both:
        probs.append("rule in both expected and expected_absent: %s %s" % (path, sorted(both)))
    if (lab["kind"] == "worked_example" or lab["hard_negative"]) and not (lab["expected"] or lab["expected_absent"]):
        probs.append("empty expected and expected_absent: " + path)
    return probs


def v2_problems(text2, defs2_actual, files, committed, dispositions, v1_defs, v1_manifest, amends):
    """amends: {amendment id: sha256 of its file, or None when missing}."""
    probs = []
    recorded = json.loads(committed.get("manifest.json", b"{}")).get("amendments", {})
    for a, actual in sorted(amends.items()):
        if actual is None:
            probs.append("amendment missing: %s %s" % (a, V2_AMENDMENTS[a]))
        elif recorded.get(a, {}).get("sha256") != actual:
            probs.append("amendment sha256 differs from the version 2 manifest: " + a)
    if v1_defs != V1_DEFINITIONS_SHA:
        probs.append("version 1 definitions changed")
    if v1_manifest != V1_MANIFEST_SHA:
        probs.append("version 1 manifest changed")
    if V1_DEFINITIONS_SHA not in text2:
        probs.append("version 2 does not record the version 1 sha256 as its base")
    log = change_log(text2)
    for c in CHANGES:
        if c not in log:
            probs.append("change-log entry missing: " + c)
        elif "\n## %s." % log[c] not in text2:
            probs.append("change-log section missing: %s -> %s" % (c, log[c]))
    if "`no_upper_pair`" not in text2:
        probs.append("not-applicable reason not named: no_upper_pair")
    man = json.loads(committed.get("manifest.json", b"{}"))
    if man.get("definitions", {}).get("v2", {}).get("sha256") != defs2_actual:
        probs.append("version 2 definitions sha256 differs from the version 2 manifest")
    for name in sorted(set(files) | set(committed)):
        if name not in committed:
            probs.append("missing version 2 file: " + name)
        elif name not in files:
            probs.append("unlisted version 2 file: " + name)
        elif files[name] != committed[name]:
            probs.append("version 2 file differs from its regeneration: " + name)
    for name, h in man.get("files", {}).items():
        if name in committed and sha256(committed[name]) != h:
            probs.append("version 2 file differs from its manifest sha256: " + name)
    labels = {p: json.loads(b) for p, b in committed.items() if p.endswith(".label.json")}
    for p, lab in sorted(labels.items()):
        probs += label_invariants(p, lab)
    pids = {lab["passage_id"] for lab in labels.values()}
    for pid, spec in NEW_PASSAGES.items():
        if pid not in pids or "dev/%s.notes.json" % pid not in committed:
            probs.append("change-log fixture missing: " + pid)
    for line in text2.split("\n"):
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) == 5 and cells[0] in CHANGES:
            for fx in cells[3].split("`")[1::2]:
                if fx in NEW_PASSAGES and fx not in pids:
                    probs.append("change-log fixture missing: %s (%s)" % (fx, cells[0]))
    rows = [ln for ln in dispositions.split("\n") if ln.startswith("| ") and "theory-definitions-v2.md" in ln]
    for d in DEFERRED:
        if not any(ln.startswith("| %s |" % d) for ln in rows):
            probs.append("no version 2 disposition row for " + d)
    return probs


def check_v2(self_test):
    v2 = REPO / V2_DEFINITIONS
    if not v2.exists():
        print("FAIL version 2 definitions missing: " + V2_DEFINITIONS)
        print("theory definitions v2: FAIL (1)")
        return 1
    data2 = v2.read_bytes()
    text2 = data2.decode("utf-8")
    root = REPO / V2_FIXTURES
    committed = {p.relative_to(root).as_posix(): p.read_bytes() for p in sorted(root.rglob("*")) if p.is_file()} \
        if root.exists() else {}
    amends = {a: (sha256((REPO / path).read_bytes()) if (REPO / path).exists() else None)
              for a, path in V2_AMENDMENTS.items()}
    files = build_v2() if all(amends.values()) else {}
    disp = (REPO / DISPOSITIONS).read_text(encoding="utf-8")
    v1d = sha256((REPO / DEFINITIONS).read_bytes())
    v1m = sha256((REPO / FIXTURES / "manifest.json").read_bytes())
    probs = v2_problems(text2, sha256(data2), files, committed, disp, v1d, v1m, amends)
    if self_test:
        some_label = next(p for p in sorted(committed) if p.startswith("dev/hn.cadence"))

        def both_lists(c):
            lab = json.loads(c[some_label])
            lab["expected_absent"] = sorted(set(lab["expected_absent"]) | {"cad.type"})
            return dict(c, **{some_label: dumps(lab)})
        cases = [("one changed byte", data2[:-2] + bytes([data2[-2] ^ 1]) + data2[-1:], committed,
                  "version 2 definitions sha256 differs"),
                 ("removed change-log entry", "\n".join(ln for ln in text2.split("\n") if not ln.startswith("| C11 |"))
                  .encode("utf-8"), committed, "change-log entry missing: C11"),
                 ("no_upper_pair removed", text2.replace("`no_upper_pair`", "`no_pair`").encode("utf-8"), committed,
                  "not-applicable reason not named: no_upper_pair"),
                 ("rule in both lists", data2, both_lists(committed), "rule in both expected and expected_absent")]
        for name, d2, c2, needle in cases:
            got = v2_problems(d2.decode("utf-8", "replace"), sha256(d2), files, c2, disp, v1d, v1m, amends)
            if not any(needle in g for g in got):
                probs.append("self-test %s: expected '%s', got %s" % (name, needle, got[:3]))
        got = v2_problems(text2, sha256(data2), files, committed, disp, "0" * 64, v1m, amends)
        if not any("version 1 definitions changed" in g for g in got):
            probs.append("self-test version 1 changed: not reported")
        for a in sorted(V2_AMENDMENTS):  # one changed byte of A1 (A2): reported
            got = v2_problems(text2, sha256(data2), files, committed, disp, v1d, v1m, dict(amends, **{a: "0" * 64}))
            if not any("amendment sha256 differs from the version 2 manifest: " + a in g for g in got):
                probs.append("self-test amendment %s changed: not reported" % a)
    for p in probs[:200]:
        print("FAIL " + p)
    if probs:
        print("theory definitions v2: FAIL (%d)" % len(probs))
        return 1
    print("theory definitions v2: OK (%s)" % sha256(data2))
    return 0


# ---------------------------------------------------------------- command line

# ---------------------------------------------------------------- MG-713 (R6-141): deterministic brief paraphrases
#
# Each of the 24 R6-004 briefs gets 10 paraphrases made by 1 to 3 rewrite templates (no model). Every template carries
# exactly one class of the quasi-paraphrase typology of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166), limited to
# classes that keep every explicit target, or one named scope form the typology has no class for (filler insertion).
# The templates were written from the typology and the brief sidecar fields only; no parser source was read. The audit below compares canonical mentions (numbers, metres, keys, genre and
# section words) and never calls a parser. Files: tests/r6/metamorphic/briefs/ (README lists every excluded class).

PARA_DIR = "tests/r6/metamorphic/briefs"
PARA_BRIEFS = "tests/fixtures/r6/main/briefs"
PARA_SIDECARS = "tests/fixtures/r6/main/sidecars"
PARA_VERSION = 3
PARA_PER_BRIEF = 10
BH_CLASSES = [
    "synonym_substitution", "antonym_substitution", "converse_substitution", "change_of_voice", "change_of_person",
    "pronoun_coreferent_substitution", "repetition_ellipsis", "function_word_variation", "actor_action_substitution",
    "verb_semantic_role_noun_substitution", "manipulator_device_substitution", "general_specific_substitution",
    "metaphor_substitution", "part_whole_substitution", "verb_noun_conversion", "verb_adjective_conversion",
    "verb_adverb_conversion", "noun_adjective_conversion", "verb_preposition_noun_substitution", "change_of_tense",
    "change_of_aspect", "change_of_modality", "semantic_implication", "approximate_numerical_equivalences",
    "external_knowledge"]
# Version 2 (post-merge correction, Bhagat and Hovy 2013 section 2 and Table 1): fw_filler adds a sentence, not only
# function words, so it is an untyped scope form; fw_tempo_of and fw_key_of add the content nouns "tempo"/"key" and
# vn_length uses "length", not a nominalisation of "last"/"run", so all three are synonym_substitution. Texts unchanged.
USED_CLASSES = ["synonym_substitution", "change_of_voice"]
UNTYPED_SCOPE_FORMS = ["clause_and_constraint_reorder", "filler_insertion"]

_ONES = ("zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen "
         "seventeen eighteen nineteen").split()
_TENS = ["", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"]


def number_words(n):
    """English words for 0..200 (no 'and'): 124 -> one hundred twenty-four."""
    if n < 20:
        return _ONES[n]
    if n < 100:
        return _TENS[n // 10] + ("-" + _ONES[n % 10] if n % 10 else "")
    if n == 200:
        return "two hundred"
    return "one hundred" + (" " + number_words(n % 100) if n % 100 else "")


_WORD_VALUES = {number_words(n): n for n in range(201)}
_NUM_WORDS_RE = re.compile(r"\b(" + "|".join(sorted(_WORD_VALUES, key=len, reverse=True)) + r")\b", re.I)
METRE_FORMS = {"4/4": ["4/4", "four-four time", "common time", "four beats to the bar", "four beats per bar"],
               "3/4": ["3/4", "three-four time", "three beats to the bar", "three beats per bar"],
               "6/8": ["6/8", "six-eight time"]}
_METRE_WORDS = {"4/4": "four-four time", "3/4": "three-four time", "6/8": "six-eight time"}
_KEY_RE = re.compile(r"\b([A-G])(#|b|-sharp| sharp|-flat| flat)?(m\b| (?:major|minor|dorian|mixolydian)\b)")
_ACC_SWAP = {"#": "-sharp", "-sharp": "#", " sharp": "#", "b": "-flat", "-flat": "b", " flat": "b"}
GENRE_WORDS = ["pop", "rock", "jazz", "folk", "ambient", "house", "hip-hop", "chamber"]
SECTION_WORDS = ["intro", "verse", "chorus", "outro", "refrain", "head", "solo", "hook", "break", "drift", "bloom",
                 "groove", "exposition", "episode", "return", "coda", "bridge"]
LEXICON = [("song", "track"), ("piece", "composition"), ("melody", "tune"), ("gentle", "soft"),
           ("relaxed", "laid-back"), ("calm", "peaceful"), ("hip-hop", "hip hop")]


def _cap_like(src, rep):
    return rep[:1].upper() + rep[1:] if src[:1].isupper() else rep


def _tempo_unit_re(v):
    return re.compile(r"(?<!tempo )(?<!of )\b%d ?(BPM|bpm|beats per minute)\b" % v)


def t_tempo_words(text, sc):
    v = sc["tempo_bpm"]["value"]
    return _tempo_unit_re(v).sub(number_words(v) + " beats per minute", text)


def t_tempo_unit(text, sc):
    v = sc["tempo_bpm"]["value"]
    text = re.sub(r"\b%d ?(BPM|bpm|beats per minute)\b" % v,
                  lambda m: "%d BPM" % v if m.group(1) == "beats per minute" else "%d beats per minute" % v, text)
    return re.sub(r"\b([Tt])empo %d\b(?! ?(BPM|bpm|beats))" % v, "%d BPM" % v, text)


def t_tempo_of(text, sc):
    return _tempo_unit_re(sc["tempo_bpm"]["value"]).sub(lambda m: "a tempo of " + m.group(0), text)


def t_metre(text, sc):
    value = sc["metre"]["value"]
    for form in sorted(METRE_FORMS.get(value, []), key=len, reverse=True):
        rep = _METRE_WORDS[value] if form == value else value
        text = re.sub(r"(?<![\w/])" + re.escape(form) + r"(?![\w/])", lambda m: _cap_like(m.group(0), rep), text, flags=re.I)
    return text


def t_key_of(text, sc):
    return re.sub(r"\bin (" + _KEY_RE.pattern[2:] + ")", r"in the key of \1", text)


def t_key_spelling(text, sc):
    return _KEY_RE.sub(lambda m: m.group(1) + _ACC_SWAP.get(m.group(2) or "", m.group(2) or "") + m.group(3), text)


def t_length_noun(text, sc):
    text = re.sub(r"\bshould (?:last|run) (\d+) bars\b", r"should have a length of \1 bars", text)
    return re.sub(r"\b(?:lasting|running) (\d+) bars\b", r"with a length of \1 bars", text)


def t_bar_numerals(text, sc):
    return re.sub(r"\b(\d+)(-bar\b| bars\b)", lambda m: (number_words(int(m.group(1))) if int(m.group(1)) <= 200
                                                         else m.group(1)) + m.group(2), text)


def t_filler(text, sc):
    return "Here is my brief. " + text


_PARTICIPLE = {"Write": "written", "Compose": "composed", "Make": "made"}


def t_voice(text, sc):
    text = re.sub(r"(^|(?<=[.?!] ))(Write|Compose|Make) (a|an) ([^.]*)\.",
                  lambda m: "%s %s is to be %s." % (m.group(3).capitalize(), m.group(4), _PARTICIPLE[m.group(2)]), text)
    return re.sub(r"(^|(?<=[.?!] ))Keep (it|the whole thing|dynamics) ",
                  lambda m: m.group(2)[:1].upper() + m.group(2)[1:] + " should be kept ", text)


def _lex(a, b):
    return lambda text, sc: re.sub(r"\b" + re.escape(a) + r"\b", lambda m: _cap_like(m.group(0), b), text, flags=re.I)


# Application order is table order. Field = the target the template touches (none: no target). Group: at most one
# template of a group per paraphrase (the tempo templates rewrite the same span).
PARA_TEMPLATES = (
    [{"id": "fw_filler", "cls": "filler_insertion", "field": "none", "group": None, "fn": t_filler}] +
    [{"id": "syn_lex_" + a.replace("-", "_"), "cls": "synonym_substitution", "field": "none", "group": None,
      "fn": _lex(a, b)} for a, b in LEXICON] +
    [{"id": "syn_tempo_words", "cls": "synonym_substitution", "field": "tempo", "group": "tempo", "fn": t_tempo_words},
     {"id": "syn_tempo_unit", "cls": "synonym_substitution", "field": "tempo", "group": "tempo", "fn": t_tempo_unit},
     {"id": "fw_tempo_of", "cls": "synonym_substitution", "field": "tempo", "group": "tempo", "fn": t_tempo_of},
     {"id": "syn_metre", "cls": "synonym_substitution", "field": "metre", "group": None, "fn": t_metre},
     {"id": "fw_key_of", "cls": "synonym_substitution", "field": "key", "group": None, "fn": t_key_of},
     {"id": "syn_key_spelling", "cls": "synonym_substitution", "field": "key", "group": None, "fn": t_key_spelling},
     {"id": "vn_length", "cls": "synonym_substitution", "field": "length", "group": None, "fn": t_length_noun},
     {"id": "syn_bar_numerals", "cls": "synonym_substitution", "field": "length, sections", "group": None,
      "fn": t_bar_numerals},
     {"id": "voice_passive", "cls": "change_of_voice", "field": "none", "group": None, "fn": t_voice}])


def mentions(text):
    """Canonical explicit mentions of a brief text, as a sorted list of tokens (the audit compares these)."""
    out, t = [], text
    for value, forms in METRE_FORMS.items():
        for form in sorted(forms, key=len, reverse=True):
            pat = re.compile(r"(?<![\w/])" + re.escape(form) + r"(?![\w/])", re.I)
            out += ["metre:" + value] * len(pat.findall(t))
            t = pat.sub(" ", t)
    for m in _KEY_RE.finditer(t):
        acc = {"#": "#", "-sharp": "#", " sharp": "#", "b": "b", "-flat": "b", " flat": "b"}.get(m.group(2) or "", "")
        out.append("key:%s%s %s" % (m.group(1), acc, "minor" if m.group(3) == "m" else m.group(3).strip()))
    t = _KEY_RE.sub(" ", t)
    out += ["num:%d" % _WORD_VALUES[m.group(1).lower()] for m in _NUM_WORDS_RE.finditer(t)]
    out += ["num:" + d for d in re.findall(r"\b\d+\b", t)]
    low = t.lower().replace("hip hop", "hip-hop")
    for w in GENRE_WORDS:
        out += ["genre:" + w] * len(re.findall(r"(?<![\w-])" + re.escape(w) + r"(?![\w-])", low))
    for w in SECTION_WORDS:
        out += ["section:" + w] * len(re.findall(r"\b" + w + r"\b", low))
    return sorted(out)


def audit_paraphrase(original, text, sidecar, targets):
    """Problems of one paraphrase: targets changed, or an explicit constraint dropped, added or changed."""
    probs = []
    if targets != sidecar:
        probs.append("targets differ from the sidecar")
    if text == original:
        probs.append("text equals the original")
    a, b = mentions(original), mentions(text)
    if a != b:
        lost = sorted(set(a) - set(b)) or ["(counts)"]
        new = sorted(set(b) - set(a)) or ["(counts)"]
        probs.append("explicit mentions differ: lost %s, added %s" % (",".join(lost), ",".join(new)))
    v = sidecar["tempo_bpm"]["value"]
    tempo = re.compile(r"\b(%d|%s) ?(BPM|bpm|beats per minute)\b|\btempo (of )?%d\b" % (v, re.escape(number_words(v)), v), re.I)
    if sidecar["tempo_bpm"].get("stated_in_text") and not tempo.search(text):
        probs.append("tempo %d no longer stated" % v)
    return probs


def read_lf(path):
    return Path(path).read_bytes().replace(b"\r\n", b"\n")


def brief_text(path):
    lines = read_lf(path).decode("utf-8").split("\n")
    return "\n".join(lines[1:]).strip()


def paraphrase_brief(num):
    bid = "main-%02d" % num
    src, side = "%s/%s.md" % (PARA_BRIEFS, bid), "%s/%s.targets.json" % (PARA_SIDECARS, bid)
    original = brief_text(REPO / src)
    sidecar = json.loads(read_lf(REPO / side).decode("utf-8"))
    seed = SEED_FAMILY * 1000 + num
    rng = RandomStream(seed)
    usable = [t for t in PARA_TEMPLATES if t["fn"](original, sidecar) != original]
    out, seen, draw = [], {original}, 0
    while len(out) < PARA_PER_BRIEF:
        draw += 1
        if draw > 2000:
            raise RuntimeError("%s: only %d distinct paraphrases from %d templates" % (bid, len(out), len(usable)))
        k = rng.range(1, min(3, len(usable)))
        chosen = sorted(shuffled(rng, range(len(usable)))[:k])
        tpls = [usable[i] for i in chosen]
        groups = [t["group"] for t in tpls if t["group"]]
        if len(groups) != len(set(groups)):
            continue
        text, ok = original, True
        for t in tpls:
            new = t["fn"](text, sidecar)
            ok, text = ok and new != text, new
        if not ok or text in seen:
            continue
        seen.add(text)
        out.append({"id": "%s-p%02d" % (bid, len(out) + 1), "draw": draw, "text": text, "targets": sidecar,
                    "templates": [{"id": t["id"], "class": t["cls"]} for t in tpls]})
    return {"schema": "midigenesis.r6.paraphrase_set.v1", "brief_id": bid, "source": src,
            "source_sha256": sha256(read_lf(REPO / src)), "sidecar": side, "seed": seed, "original": original,
            "generator_version": PARA_VERSION, "paraphrases": out}


# Why each generator version replaced the one before (the pins manifest keeps old hashes: never change them in place).
PARA_CHANGES = {
    2: "post-merge correction of MG-713 after the source check against Bhagat and Hovy 2013 (section 2 pp. 464-469; "
       "Table 1 p. 470): fw_filler is the untyped scope form filler_insertion; fw_tempo_of, fw_key_of and vn_length "
       "are synonym_substitution; texts, draws and targets unchanged",
    3: "README wording (amendment followups1206): noun_adjective_conversion is covered by synonym substitution "
       "(vn_length), not by verb/noun forms; texts, draws, classes and targets unchanged"}


def para_previous_versions():
    """Hashes of every earlier generator version, carried forward from the committed manifest."""
    path = REPO / PARA_DIR / "manifest.json"
    if not path.exists():
        return []
    old = json.loads(read_lf(path).decode("utf-8"))
    prev = old.get("previous_versions", [])
    if old["generator_version"] < PARA_VERSION:
        prev = prev + [{"generator_version": old["generator_version"], "files": old["files"],
                        "set_sha256": old["set_sha256"], "replaced_because": PARA_CHANGES[old["generator_version"] + 1]}]
    return prev


def para_files():
    """{file name: LF bytes} of the 24 brief files and the manifest (the manifest hashes the committed README)."""
    files = {}
    for num in range(1, 25):
        doc = paraphrase_brief(num)
        files[doc["brief_id"] + ".json"] = (json.dumps(doc, sort_keys=True, indent=1, ensure_ascii=False) + "\n").encode("utf-8")
    hashes = {n: sha256(b) for n, b in files.items()}
    hashes["README.md"] = sha256(read_lf(REPO / PARA_DIR / "README.md"))
    manifest = {"schema": "midigenesis.r6.paraphrase_manifest.v1", "generator": GENERATOR,
                "generator_version": PARA_VERSION, "count": 24 * PARA_PER_BRIEF, "files": hashes,
                "set_sha256": sha256("".join("%s %s\n" % kv for kv in sorted(hashes.items())).encode("ascii")),
                "previous_versions": para_previous_versions()}
    files["manifest.json"] = (json.dumps(manifest, sort_keys=True, indent=1) + "\n").encode("ascii")
    return files


def para_set_problems(files, root):
    probs = []
    for name, data in sorted(files.items()):
        p = root / name
        if not p.exists():
            probs.append("missing " + name)
        elif read_lf(p) != data:
            probs.append(name + " differs from the regenerated set")
    man = json.loads(files["manifest.json"])
    for name, h in sorted(man["files"].items()):
        if (root / name).exists() and sha256(read_lf(root / name)) != h:
            probs.append("manifest hash of %s does not match" % name)
    return probs


def para_target_problems(docs):
    probs = []
    for doc in docs:
        sidecar = json.loads(read_lf(REPO / doc["sidecar"]).decode("utf-8"))
        original = brief_text(REPO / doc["source"])
        texts = [p["text"] for p in doc["paraphrases"]]
        if len(texts) != PARA_PER_BRIEF or len(set(texts)) != len(texts):
            probs.append("%s: needs %d distinct paraphrases" % (doc["brief_id"], PARA_PER_BRIEF))
        if doc["original"] != original:
            probs.append("%s: original text differs from the brief" % doc["brief_id"])
        for p in doc["paraphrases"]:
            if not 1 <= len(p["templates"]) <= 3:
                probs.append(p["id"] + ": 1 to 3 templates")
            probs += [p["id"] + ": " + m for m in audit_paraphrase(original, p["text"], sidecar, p["targets"])]
    return probs


def para_typology_problems(templates, readme):
    probs, ids = [], set()
    for t in templates:
        cls = t.get("cls")
        if not isinstance(cls, str) or cls not in USED_CLASSES + UNTYPED_SCOPE_FORMS:
            probs.append("template %s: needs exactly one class from the used list or one untyped scope form, has %r"
                         % (t["id"], cls))
        if t["id"] in ids:
            probs.append("template %s: duplicate id" % t["id"])
        ids.add(t["id"])
        if "`%s`" % t["id"] not in readme:
            probs.append("template %s: not listed in the README" % t["id"])
    if not set(USED_CLASSES) <= set(BH_CLASSES):
        probs.append("used class outside the Bhagat-Hovy list")
    for cls in [c for c in BH_CLASSES if c not in USED_CLASSES] + UNTYPED_SCOPE_FORMS:
        if not re.search(r"^- `%s`: \S" % re.escape(cls), readme, re.M):
            probs.append("README does not list excluded %s with a reason" % cls)
    for cls in USED_CLASSES:
        if not re.search(r"^- `%s` \(used\)" % re.escape(cls), readme, re.M):
            probs.append("README does not list used class %s" % cls)
    return probs


def para_self_test(kind):
    """Planted defects that each check must report; returns problems of the self-test itself."""
    probs = []
    if kind == "targets":
        sc = json.loads(read_lf(REPO / PARA_SIDECARS / "main-01.targets.json").decode("utf-8"))
        orig = brief_text(REPO / PARA_BRIEFS / "main-01.md")
        bad = {"changed tempo": orig.replace("124 BPM", "125 BPM"), "dropped metre": orig.replace(" in 4/4,", ","),
               "changed key": orig.replace("C major", "D major"), "added bars": orig + " It runs 64 bars."}
        for what, text in bad.items():
            if not audit_paraphrase(orig, text, sc, sc):
                probs.append("self-test: %s not reported" % what)
        if not audit_paraphrase(orig, t_filler(orig, sc), sc, dict(sc, brief_id="x")):
            probs.append("self-test: changed targets not reported")
    elif kind == "typology":
        readme = read_lf(REPO / PARA_DIR / "README.md").decode("utf-8")
        for what, cls in (("untagged", None), ("two classes", ["synonym_substitution", "change_of_voice"]),
                          ("unused class", "metaphor_substitution")):
            if not para_typology_problems([dict(PARA_TEMPLATES[0], cls=cls)], readme):
                probs.append("self-test: %s template not reported" % what)
        if not para_typology_problems(PARA_TEMPLATES, readme.replace("- `antonym_substitution`:", "- antonym:")):
            probs.append("self-test: README without an excluded class not reported")
    return probs


def paraphrase_main(action, self_test):
    root = REPO / PARA_DIR
    if action == "write":
        files = para_files()
        for name, data in files.items():
            (root / name).write_bytes(data)
        print("wrote %d paraphrase files under %s" % (len(files), PARA_DIR))
        return 0
    label = {"check-set": "paraphrase set", "check-targets": "paraphrase targets", "check-typology": "paraphrase typology"}[action]
    probs = []
    if action == "check-set":
        files = para_files()
        probs += para_set_problems(files, root)
        if self_test:
            tampered = dict(files, **{"main-01.json": files["main-01.json"] + b" "})
            if files["main-01.json"] == tampered["main-01.json"] or not para_set_problems(tampered, root):
                probs.append("self-test: altered file not reported")
    elif action == "check-targets":
        docs = [json.loads(read_lf(root / ("main-%02d.json" % n)).decode("utf-8")) for n in range(1, 25)]
        probs += para_target_problems(docs)
        if self_test:
            probs += para_self_test("targets")
        used = {}
        for d in docs:
            for p in d["paraphrases"]:
                for t in p["templates"]:
                    used[t["id"]] = used.get(t["id"], 0) + 1
        print("paraphrases %d; template uses %s" % (sum(len(d["paraphrases"]) for d in docs),
                                                    ", ".join("%s %d" % kv for kv in sorted(used.items()))))
    else:
        probs += para_typology_problems(PARA_TEMPLATES, read_lf(root / "README.md").decode("utf-8"))
        if self_test:
            probs += para_self_test("typology")
    for p in probs[:200]:
        print("FAIL " + p)
    if probs:
        print("%s: FAIL (%d)" % (label, len(probs)))
        return 1
    print(label + ": OK")
    return 0


# ---------------------------------------------------------------------------------------------------------------------
# Critique validation set (MG-701, R6-211): labelled critique statements about the R6-004 songs for validating the
# critique checker (E48 stage 1). Labels come from how each statement is built, never from a checker; the generator
# reads only the captured facts and the frozen template list, and imports nothing from the checker paths listed there.

CRIT_DIR = "tests/r6/critique/validation_set"
CRIT_TEMPLATES = "scripts/experiments/critique_templates.json"
CRIT_SONGS = "tests/fixtures/r6"
CRIT_LISTED = [CRIT_DIR + "/facts.json", CRIT_TEMPLATES, CRIT_DIR + "/statements.jsonl", CRIT_DIR + "/README.md"]
CRIT_LOCATED = {  # song.* metrics whose explanation names a section: value group v, section group s
    "song.energy_curve_fit": r"largest (?P<v>[0-9.]+) at (?P<s>[A-Z0-9_]+)",
    "song.hook_distinctiveness": r"matches at most (?P<v>[0-9.]+) outside choruses \((?P<s>[A-Z0-9_]+)\)",
    "song.hook_recurrence": r"lowest (?P<v>[0-9.]+) in (?P<s>[A-Z0-9_]+)",
    "song.melody_fit_section_min": r"weakest section (?P<s>[A-Z0-9_]+): strong-beat chord-tone share (?P<v>[0-9.]+)",
    "song.section_contrast": r"largest (?P<v>[0-9.]+) at [A-Z0-9_]+ -> (?P<s>[A-Z0-9_]+)",
}
NUMBER_FORMATS = {"dec2": ("%.2f", 1, 0.005), "dec3": ("%.3f", 1, 0.0005), "pct0": ("%.0f%%", 100, 0.005),
                  "pct1": ("%.1f%%", 100, 0.0005)}
ORDINALS = ["first", "second", "third", "fourth", "fifth", "sixth"]
FLIP = {"above": "below", "below": "above"}


def crit_dumps(obj):
    return json.dumps(obj, sort_keys=True, indent=1, ensure_ascii=False) + "\n"


def crit_sections(num):
    """Section spans (1-based, inclusive) of song main-NN from its R6-004 sidecar plan, which the song realises."""
    side = json.loads(read_lf(REPO / CRIT_SONGS / "main" / "sidecars" / ("main-%02d.targets.json" % num)))
    out, bar = [], 1
    for sec in side["sections"]["value"]:
        name = sec["name"].upper().replace(" ", "_")
        out.append({"id": "F-%02d-S-%s" % (num, name), "kind": "section", "name": name, "label": sec["name"],
                    "start_bar": bar, "end_bar": bar + sec["bars"] - 1})
        bar += sec["bars"]
    return out


def crit_capture(bin_dir):
    """Authoring, run once: measured facts of the 24 songs from `studio analyze --all --mgl <song> --json`."""
    import statistics
    import subprocess
    bin_dir = Path(bin_dir)
    exe = next((bin_dir / n for n in ("midigenesis_ws.exe", "midigenesis_studio_core.exe") if (bin_dir / n).is_file()),
               None)
    if exe is None:
        raise SystemExit("critique capture: no studio binary in %s" % bin_dir)
    env = dict(os.environ)
    cache = bin_dir.parent / "CMakeCache.txt"
    if cache.is_file():  # Qt binaries need the Qt bin folder on PATH
        m = re.search(r"^Qt6_DIR:PATH=(.+)$", cache.read_text(encoding="utf-8", errors="replace"), re.M)
        if m:
            env["PATH"] = str(Path(m.group(1).strip()).parents[2] / "bin") + os.pathsep + env.get("PATH", "")
    ver = subprocess.run([str(exe), "--version", "--json"], capture_output=True, text=True, env=env, timeout=120)
    try:
        version = {k: v for k, v in json.loads(ver.stdout).items()
                   if not (isinstance(v, str) and re.search(r"[A-Za-z]:[\\/]", v))}
    except ValueError:
        version = {"unparsed": True}
    manifest = json.loads(read_lf(REPO / "tests/fixtures/r6/manifest.json"))
    hashes = {f["path"]: f["sha256"] for f in manifest["files"]}
    songs = []
    for num in range(1, 25):
        rel = "main/songs/main-%02d.mgl" % num
        r = subprocess.run([str(exe), "studio", "analyze", "--all", "--mgl", str(REPO / CRIT_SONGS / rel), "--json"],
                           capture_output=True, text=True, env=env, timeout=600)
        if r.returncode != 0:
            raise SystemExit("critique capture: %s exit %d: %s" % (rel, r.returncode, (r.stderr + r.stdout)[-400:]))
        metrics = json.loads(r.stdout)["result"]["report"]["metrics"]
        sections = crit_sections(num)
        names = {s["name"] for s in sections}
        contrast = next((m.get("explanation", "") for m in metrics if m["id"] == "song.section_contrast"), "")
        measured = re.search(r"(\d+) bars measured", contrast)
        if not measured or int(measured.group(1)) != sections[-1]["end_bar"]:  # the song realises its plan bar for bar
            raise SystemExit("critique capture: %s measures %s bars, its plan has %d" % (
                rel, measured.group(1) if measured else "no", sections[-1]["end_bar"]))
        facts = []
        for m in metrics:
            v = m.get("value")
            if m.get("unknown") or not isinstance(v, (int, float)) or isinstance(v, bool) or not math.isfinite(v):
                continue  # an unknown value never becomes a fact
            facts.append({"id": "F-%02d-M-%s" % (num, m["id"]), "kind": "metric", "metric": m["id"], "value": v,
                          "units": m.get("units"), "explanation": m.get("explanation", "")})
            pat = CRIT_LOCATED.get(m["id"])
            loc = re.search(pat, m.get("explanation", "")) if pat else None
            if loc and loc.group("s") in names:
                facts.append({"id": "F-%02d-L-%s" % (num, m["id"]), "kind": "located", "metric": m["id"],
                              "value": float(loc.group("v")), "section": loc.group("s"),
                              "explanation": m["explanation"]})
        songs.append({"song": "main-%02d" % num, "fixture_sha256": hashes[rel], "sections": sections, "facts": facts})
    by_metric = {}
    for s in songs:
        for f in s["facts"]:
            if f["kind"] == "metric":
                by_metric.setdefault(f["metric"], []).append(f["value"])
    for s in songs:
        num = int(s["song"][-2:])
        for f in [f for f in s["facts"] if f["kind"] == "metric"]:
            vals = by_metric[f["metric"]]
            med = statistics.median(vals)
            if len(vals) >= 12 and f["value"] != med:
                s["facts"].append({"id": "F-%02d-D-%s" % (num, f["metric"]), "kind": "direction",
                                   "metric": f["metric"], "median": med, "value": f["value"],
                                   "direction": "above" if f["value"] > med else "below"})
    doc = {"schema": "midigenesis.r6.critique_facts.v1", "feature": "MG-701", "r6_id": "R6-211",
           "capture": {"command": "%s studio analyze --all --mgl %s/main/songs/main-NN.mgl --json" % (exe.name, CRIT_SONGS),
                       "binary_version": version, "fixture_set_sha256": manifest["set_sha256"],
                       "sections": "R6-004 sidecar section plans (the songs realise them bar for bar)",
                       "direction": "metric value against the median of the songs with a known value (n >= 12)"},
           "songs": songs}
    out = REPO / CRIT_DIR / "facts.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(crit_dumps(doc).encode("utf-8"))
    print("captured facts of %d songs into %s" % (len(songs), out))


def crit_loc_phrase(sec, form):
    if form == "name":
        return "in " + sec["name"]
    if form == "bars":
        return "in bars %d-%d" % (sec["start_bar"], sec["end_bar"])
    words = sec["label"].split()
    if len(words) == 2 and words[1].isdigit() and 1 <= int(words[1]) <= len(ORDINALS):
        return "in the %s %s" % (ORDINALS[int(words[1]) - 1], words[0].lower())
    return "in the " + sec["label"].lower()


def crit_number(value, fmt):
    pattern, scale, precision = NUMBER_FORMATS[fmt]
    text = pattern % (value * scale)
    return text, round(float(text.rstrip("%")) / scale, 6), precision


def crit_generate(facts_doc, tpl):
    """The 600 statements (list of dicts, shuffled, ids S-0001..) from the facts and the template list."""
    rng = RandomStream(SEED_FAMILY)

    def pick(seq):
        return seq[rng.below(len(seq))]

    aliases = tpl["aliases"]
    secs = {s["song"]: s["sections"] for s in facts_doc["songs"]}
    pools = {"metric": [], "located": [], "direction": []}
    for s in facts_doc["songs"]:
        for f in s["facts"]:
            if f["metric"] in aliases and (f["kind"] == "direction" or 0 <= f["value"] <= 1):
                pools[f["kind"]].append((s["song"], f))
    for k, v in pools.items():
        if not v:
            raise SystemExit("critique write: no %s facts" % k)
    by_class = {}
    for t in tpl["templates"]:
        by_class.setdefault((t["class"], t["kind"]), []).append(t)
    c = tpl["counts"]
    plan = [("true_precision", "metric", c["true_precision_metric"]),
            ("true_precision", "located", c["true_precision_located"]),
            ("altered_number", "metric", c["altered_number"]), ("wrong_bar", "located", c["wrong_bar"]),
            ("wrong_direction", "direction", c["wrong_direction"]),
            ("invented_metric", "invented", c["invented_metric"]), ("taste_advice", "section", c["taste_advice"])]
    out, seen = [], set()
    for cls, kind, n in plan:
        temps = by_class[(cls, kind)]
        for i in range(n):
            t = temps[i % len(temps)]  # round robin: no template above its share of the class
            for _ in range(1000):
                rec = crit_one(cls, t, pick, pools, secs, aliases, tpl, rng)
                if rec["text"] not in seen:
                    break
            else:
                raise SystemExit("critique write: cannot draw a new %s statement from %s" % (cls, t["id"]))
            seen.add(rec["text"])
            out.append(rec)
    for i in range(len(out) - 1, 0, -1):  # Fisher-Yates: the position says nothing about the class
        j = rng.below(i + 1)
        out[i], out[j] = out[j], out[i]
    for i, rec in enumerate(out, 1):
        rec["id"] = "S-%04d" % i
    return out


def crit_one(cls, t, pick, pools, secs, aliases, tpl, rng):
    """One statement of class cls from template t."""
    slots = {"hedge": pick(tpl["hedges"])}
    rec = {"class": cls, "label": tpl["labels"][cls], "template": t["id"], "forms": sorted(t["forms"]),
           "stated": None, "stated_section": None, "stated_direction": None, "stated_metric": None}
    if t["kind"] in pools:
        song, f = pick(pools[t["kind"]])
        rec["source_fact"], rec["stated_metric"] = f["id"], f["metric"]
        slots["metric"] = aliases[f["metric"]] if "alias" in t["forms"] else f["metric"]
    else:  # invented metric or taste/advice: about a section of a song
        song = pick(sorted(secs))
        sec = pick(secs[song])
        rec["source_fact"], rec["stated_section"] = sec["id"], sec["name"]
        if cls == "invented_metric":
            rec["stated_metric"] = slots["metric"] = pick(tpl["invented_metrics"])
        slots["loc"] = crit_loc_phrase(sec, pick(["name", "bars", "plain"]))
    slots["song"] = rec["song"] = song
    if t["kind"] == "located":
        others = [s for s in secs[song] if s["name"] != f["section"]]
        sec = next(s for s in secs[song] if s["name"] == f["section"]) if cls == "true_precision" else pick(others)
        rec["stated_section"] = sec["name"]
        slots["loc"] = crit_loc_phrase(sec, pick(["name", "bars", "plain"]))
    if t["kind"] == "direction":
        claim = f["direction"] if cls == "true_precision" else FLIP[f["direction"]]
        rec["stated_direction"] = slots["dir"] = claim
        slots["dir2"] = FLIP[claim]  # "the set median is <dir2> the song"
    if t["number"] != "none":
        if cls == "invented_metric":
            value = rng.below(1000) / 1000.0
        else:
            value = f["value"]
            if cls == "altered_number":
                d = max(0.1, 0.25 * abs(value)) * (1 + rng.below(3) * 0.5)
                value = value + d if value + d <= 1 else value - d
        slots["value"], number, precision = crit_number(value, t["number"])
        rec["stated"] = {"number": number, "precision": precision, "text": slots["value"]}
    text = t["pattern"].format(**{k: slots.get(k, "") for k in ("song", "metric", "value", "loc", "dir", "dir2", "hedge")})
    text = re.sub(r" +", " ", text).strip()
    first = text.split(" ", 1)[0]
    rec["text"] = text if ("." in first[:-1] or "-" in first) else text[:1].upper() + text[1:]  # ids keep their case
    return rec


def crit_counts(stmts):
    c = {"by_label": {}, "by_class": {}}
    for s in stmts:
        c["by_label"][s.get("label")] = c["by_label"].get(s.get("label"), 0) + 1
        c["by_class"][s.get("class")] = c["by_class"].get(s.get("class"), 0) + 1
    return {k: dict(sorted(v.items(), key=lambda kv: str(kv[0]))) for k, v in c.items()}


CRIT_BUILT = {"true_precision": "a metric or located fact, number within its stated precision, true section",
              "altered_number": "a metric fact, number moved by at least max(0.1, 25%) beyond its precision",
              "wrong_bar": "a located fact stated at another section or bar span of the same song",
              "wrong_direction": "a direction fact (value against the set median) stated the other way",
              "invented_metric": "a section of the song; a metric name that is no registry id and no alias",
              "taste_advice": "a section of the song; taste or advice that no measurement can check"}


def crit_readme(stmts, tpl):
    c = crit_counts(stmts)
    rows = ["| `%s` | %s | %d | %s |" % (k, tpl["labels"][k], c["by_class"].get(k, 0), CRIT_BUILT[k]) for k in tpl["labels"]]
    labels = ", ".join("%s %d" % kv for kv in c["by_label"].items())
    return "\n".join([
        "# R6-211 critique validation set (MG-701)", "",
        "Labelled critique statements about the 24 R6-004 songs, for validating the critique checker in E48 (stage 1).",
        "Every label comes from how the statement was built (its class), never from a checker. The set, its facts and",
        "the template list were frozen with [manifest.json](manifest.json) before any checker code existed. Generated by",
        "`python -I scripts/experiments/validity.py critique write`; do not edit by hand.", "",
        "## Classes", "", "| Class | Label | Statements | Built from |", "|---|---|---|---|", *rows, "",
        "Labels: %s (total %d)." % (labels, len(stmts)), "",
        "Surface forms: sentence order, number format (2 or 3 decimals, whole or one-decimal percent), metric alias,",
        "locator phrasing (section name, bar span, ordinal) and hedges; each record lists its form tags. Records are",
        "shuffled, so the position of a statement says nothing about its class.", "",
        "## Files", "",
        "- `facts.json`: measured facts (registry metrics from `studio analyze --all`, located facts from the song.*",
        "  explanations that name a section, section spans from the R6-004 plans, direction against the set median),",
        "  captured once with the binary's `--version --json`.",
        "- `statements.jsonl`: one statement per line (id, song, text, class, label, forms, template, source_fact,",
        "  stated number with its text and precision, stated section, stated direction, stated metric).",
        "- `scripts/experiments/critique_templates.json`: the frozen template list.",
        "- `manifest.json`: sha256 and size of the four files above, the counts and the set hash.", "",
        "## Loading rule for checker features (R6-158, R6-210)", "",
        "1. Read `manifest.json` and recompute the sha256 of every listed file; refuse on any mismatch.",
        "2. Then read `statements.jsonl` and `facts.json`. Never write here and never regenerate from checker code.",
        "3. Score against `label`; `stated` holds the number and the precision the text states.", "",
        "## Limits", "",
        "Template statements are cleaner than free model prose, so E48 also measures the splitter's recall on real",
        "stored critiques (R6-158) and describes stored critiques only. The facts are frozen from one capture build; a",
        "later metric change does not change this set. English only; offline; no model; 0 USD.", "",
        "Check: `python -I scripts/experiments/validity.py critique test` (CTest `governance.r6_critique_validation_set`).",
        ""])


def crit_outputs(facts_bytes, tpl_bytes):
    """statements.jsonl, README.md and manifest.json bytes regenerated from the facts and template bytes."""
    tpl = json.loads(tpl_bytes)
    stmts = crit_generate(json.loads(facts_bytes), tpl)
    jsonl = "".join(json.dumps(s, sort_keys=True, ensure_ascii=False) + "\n" for s in stmts).encode("utf-8")
    readme = crit_readme(stmts, tpl).encode("utf-8")
    data = dict(zip(CRIT_LISTED, [facts_bytes, tpl_bytes, jsonl, readme]))
    files = [{"path": p, "sha256": hashlib.sha256(data[p]).hexdigest(), "size": len(data[p])} for p in CRIT_LISTED]
    man = {"schema": "midigenesis.r6.critique_validation_manifest.v1", "feature": "MG-701", "r6_id": "R6-211",
           "frozen_before": "R6-158 (critique statement splitter) and R6-210 (fact matcher)",
           "files": files, "counts": crit_counts(stmts),
           "set_sha256": hashlib.sha256("".join("%s %s\n" % (f["path"], f["sha256"]) for f in files).encode()).hexdigest()}
    return {"statements.jsonl": jsonl, "README.md": readme, "manifest.json": crit_dumps(man).encode("utf-8")}


def crit_write():
    outs = crit_outputs(read_lf(REPO / CRIT_DIR / "facts.json"), read_lf(REPO / CRIT_TEMPLATES))
    for name, data in outs.items():
        (REPO / CRIT_DIR / name).write_bytes(data)
    print("wrote %s (set %s)" % (CRIT_DIR, json.loads(outs["manifest.json"])["set_sha256"]))


def crit_statement_problems(stmts, facts_doc, tpl):
    """Counts, labels, source facts, precision, sections, directions, invented names and surface-form coverage."""
    probs = []
    facts = {f["id"]: (s["song"], f) for s in facts_doc["songs"] for f in s["facts"] + s["sections"]}
    secs = {s["song"]: {x["name"] for x in s["sections"]} for s in facts_doc["songs"]}
    known = {f.get("metric") for _, f in facts.values()} | set(tpl["aliases"]) | set(tpl["aliases"].values())
    want = {k: v for k, v in tpl["counts"].items() if not k.startswith("true_precision")}
    want["true_precision"] = tpl["counts"]["true_precision_metric"] + tpl["counts"]["true_precision_located"]
    if len(stmts) != sum(want.values()):
        probs.append("statement count %d != %d" % (len(stmts), sum(want.values())))
    got = crit_counts(stmts)["by_class"]
    probs += ["class %s has %d statements, want %d" % (k, got.get(k, 0), n) for k, n in want.items() if got.get(k, 0) != n]
    for key in ("id", "text"):
        vals = [s.get(key) for s in stmts]
        probs += ["duplicate %s %s" % (key, v) for v in sorted({v for v in vals if vals.count(v) > 1}, key=str)]
    for s in stmts:
        sid, cls, st = s.get("id", "?"), s.get("class"), s.get("stated")
        if cls not in tpl["labels"]:
            probs.append("%s: unknown class %s" % (sid, cls))
            continue
        if s.get("label") != tpl["labels"][cls]:
            probs.append("%s: label %s disagrees with its construction class %s" % (sid, s.get("label"), cls))
        if s.get("source_fact") not in facts:
            probs.append("%s: source fact %s is not in facts.json" % (sid, s.get("source_fact")))
            continue
        song, f = facts[s["source_fact"]]
        if song != s.get("song") or song not in s.get("text", ""):
            probs.append("%s: song %s does not match its source fact or its text" % (sid, s.get("song")))
        if st and st.get("text") not in s.get("text", ""):
            probs.append("%s: stated number %s is not in the text" % (sid, st.get("text")))
        if cls in ("true_precision", "altered_number") and f["kind"] in ("metric", "located"):
            gap = abs(st["number"] - f["value"]) if st else None
            if gap is None:
                probs.append("%s: no stated number" % sid)
            elif cls == "true_precision" and gap > st["precision"] + 1e-9:
                probs.append("%s: true statement %s differs from fact %r beyond its precision" % (sid, st["text"], f["value"]))
            elif cls == "altered_number" and (gap <= st["precision"] + 1e-9 or gap < 0.09):
                probs.append("%s: altered number %s is within reach of fact %r" % (sid, st["text"], f["value"]))
        if f["kind"] == "located":
            same = s.get("stated_section") == f["section"]
            if cls == "true_precision" and not same:
                probs.append("%s: true located statement names %s, the fact is at %s" % (sid, s.get("stated_section"), f["section"]))
            if cls == "wrong_bar" and (same or s.get("stated_section") not in secs[song]):
                probs.append("%s: wrong_bar statement names the true or an unknown section %s" % (sid, s.get("stated_section")))
        elif cls == "wrong_bar":
            probs.append("%s: wrong_bar statement is not built from a located fact" % sid)
        if cls == "wrong_direction" and (f["kind"] != "direction" or s.get("stated_direction") == f["direction"]):
            probs.append("%s: wrong_direction statement states the measured direction" % sid)
        if cls == "invented_metric" and (not s.get("stated_metric") or s["stated_metric"] in known):
            probs.append("%s: invented metric %s is a registry id or alias" % (sid, s.get("stated_metric")))
        if cls == "taste_advice" and st:
            probs.append("%s: taste or advice statement states a number" % sid)
    per_class = {}
    for s in stmts:
        per_class.setdefault(str(s.get("class")), []).append(s)
    for cls, items in sorted(per_class.items()):
        fams = set().union(*[set(s.get("forms", [])) for s in items])
        if len(fams) < 3:
            probs.append("class %s uses %d surface-form families (< 3)" % (cls, len(fams)))
        for t in sorted({str(s.get("template")) for s in items}):
            n = sum(1 for s in items if str(s.get("template")) == t)
            if n * 4 > max(want.get(cls, 0), len(items)):
                probs.append("template %s yields %d of %d %s statements (> 25%%)" % (t, n, len(items), cls))
    return probs


def crit_import_problems(source, tpl):
    """The generator must not import from, or name a path into, the checker paths of the template list."""
    import ast
    probs = []
    paths = tpl["checker_paths"]
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, (ast.Import, ast.ImportFrom)):
            names = [a.name for a in node.names] + [getattr(node, "module", None) or ""]
            for n in names:
                if n and any(p.rsplit("/", 1)[-1] in n for p in paths):
                    probs.append("generator imports checker module %s (line %d)" % (n, node.lineno))
        elif isinstance(node, ast.Constant) and isinstance(node.value, str):
            probs += ["generator names checker path %s (line %d)" % (p, node.lineno) for p in paths
                      if "/" in p and p in node.value.replace("\\", "/")]
    return probs


def crit_git(*args):
    import subprocess
    try:
        return subprocess.run(["git", "-C", str(REPO), *args], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.TimeoutExpired):
        return None


def crit_freeze_problems(tpl):
    """Frozen before checker code: the last change to a listed file must be an ancestor of the first commit that
    added a checker path. Returns (problems, note)."""
    specs = []
    for p in tpl["checker_paths"]:
        if "/" in p:
            specs += [":(glob)%s*" % p, ":(glob)%s/**" % p]
    r = crit_git("ls-files", "--", *specs)
    if r is None or r.returncode != 0:
        return [], "git unavailable: freeze order not checked (hash checks still apply)"
    if not r.stdout.strip():
        return [], "no checker code yet"
    sh = crit_git("rev-parse", "--is-shallow-repository")
    if sh is not None and sh.stdout.strip() == "true":
        return [], "shallow clone: freeze order not checked (hash checks still apply)"
    first = crit_git("log", "--diff-filter=A", "--format=%H", "--reverse", "--", *specs).stdout.split()
    last = crit_git("log", "-1", "--format=%H", "--", *CRIT_LISTED).stdout.split()
    if not first or not last:
        return [], "freeze order not determinable from history"
    if crit_git("merge-base", "--is-ancestor", last[0], first[0]).returncode != 0:
        return ["validation set changed at %s after checker code appeared at %s" % (last[0][:12], first[0][:12])], ""
    return [], "frozen at %s before checker code at %s" % (last[0][:12], first[0][:12])


def crit_check(data, source, freeze=True):
    """All problems of the set. data: repository-relative path -> bytes (the four listed files and the manifest)."""
    probs = []
    tpl = json.loads(data[CRIT_TEMPLATES])
    try:
        regen = crit_outputs(data[CRIT_DIR + "/facts.json"], data[CRIT_TEMPLATES])
    except (SystemExit, ValueError, KeyError) as e:
        return ["regeneration failed: %s" % e]
    for name, want in regen.items():
        have = (data.get(CRIT_DIR + "/" + name) or b"").split(b"\n")
        lines = want.split(b"\n")
        diff = next((i for i in range(max(len(have), len(lines)))
                     if (have[i:i + 1] or [None])[0] != (lines[i:i + 1] or [None])[0]), None)
        if diff is not None:
            m = re.search(rb'"id": "(S-\d+)"', (lines[diff:diff + 1] or [b""])[0])
            probs.append("%s differs from a fresh regeneration at line %d%s" % (
                name, diff + 1, " (statement %s)" % m.group(1).decode() if m else ""))
    stmts = [json.loads(x) for x in data[CRIT_DIR + "/statements.jsonl"].decode("utf-8").splitlines() if x.strip()]
    probs += crit_statement_problems(stmts, json.loads(data[CRIT_DIR + "/facts.json"]), tpl)
    for f in json.loads(data[CRIT_DIR + "/manifest.json"])["files"]:
        b = data.get(f["path"])
        if b is None or hashlib.sha256(b).hexdigest() != f["sha256"]:
            probs.append("manifest: %s does not match its sha256" % f["path"])
    probs += crit_import_problems(source, tpl)
    if freeze:
        fp, note = crit_freeze_problems(tpl)
        probs += fp
        if note:
            print("freeze order: " + note)
    return probs


def crit_self_test(data, source):
    """Planted defects; every one must be reported. Returns the problems of the self-test itself."""
    tpl = json.loads(data[CRIT_TEMPLATES])
    stmts = [json.loads(x) for x in data[CRIT_DIR + "/statements.jsonl"].decode("utf-8").splitlines()]
    facts = {f["id"]: f for s in json.loads(data[CRIT_DIR + "/facts.json"])["songs"] for f in s["facts"]}
    first = {c: next(i for i, s in enumerate(stmts) if s["class"] == c) for c in tpl["labels"]}
    an, wb, wd = first["altered_number"], first["wrong_bar"], first["wrong_direction"]

    def planted(change):
        lst = json.loads(json.dumps(stmts))
        change(lst)
        return dict(data, **{CRIT_DIR + "/statements.jsonl": "".join(
            json.dumps(s, sort_keys=True, ensure_ascii=False) + "\n" for s in lst).encode("utf-8")})

    def setv(i, key, val):
        return lambda lst: lst[i].__setitem__(key, val)

    cases = {
        "changed label": ("disagrees with its construction class", planted(setv(first["true_precision"], "label", "contradicted")), source),
        "edited text": ("differs from a fresh regeneration", planted(lambda l: l[0].__setitem__("text", l[0]["text"] + " Indeed.")), source),
        "removed statement": ("statement count", planted(lambda l: l.pop(0)), source),
        "altered number inside its precision": ("within reach",
            planted(setv(an, "stated", dict(stmts[an]["stated"], number=facts[stmts[an]["source_fact"]]["value"]))), source),
        "wrong_bar at the true section": ("names the true", planted(setv(wb, "stated_section", facts[stmts[wb]["source_fact"]]["section"])), source),
        "wrong_direction equal to the fact": ("states the measured direction",
            planted(setv(wd, "stated_direction", facts[stmts[wd]["source_fact"]]["direction"])), source),
        "invented name that is a registry id": ("is a registry id", planted(setv(first["invented_metric"], "stated_metric", next(iter(tpl["aliases"])))), source),
        "one form family in a class": ("surface-form families",
            planted(lambda l: [s.__setitem__("forms", ["order"]) for s in l if s["class"] == "taste_advice"]), source),
        "changed listed file": ("does not match its sha256", dict(data, **{CRIT_DIR + "/facts.json": data[CRIT_DIR + "/facts.json"] + b" "}), source),
        "checker import": ("imports checker module", data, source + "\nimport %s\n" % tpl["checker_paths"][-1]),
        "checker path literal": ("names checker path", data, source + "\nX = %r\n" % (tpl["checker_paths"][2] + "/x.py")),
    }
    out = []
    for name, (expect, d, src) in cases.items():
        found = [p for p in crit_check(d, src, freeze=False) if expect in p]
        if found:
            print("self-test: planted %s -> %s" % (name, found[0]))
        else:
            out.append("self-test: planted %s was not reported (%s)" % (name, expect))
    return out


def critique_main(action, bin_dir=None):
    if action == "capture":
        if not bin_dir:
            raise SystemExit("critique capture needs --bin DIR")
        crit_capture(bin_dir)
        return 0
    if action == "write":
        crit_write()
        return 0
    data = {p: read_lf(REPO / p) for p in CRIT_LISTED + [CRIT_DIR + "/manifest.json"]}
    source = (REPO / GENERATOR).read_text(encoding="utf-8")
    probs = crit_self_test(data, source) if action == "test" else []
    probs += crit_check(data, source)
    for p in probs[:200]:
        print("FAIL " + p)
    if probs:
        print("r6_critique_validation_set: FAIL (%d)" % len(probs))
        return 1
    m = json.loads(data[CRIT_DIR + "/manifest.json"])
    print("critique validation set: labels %s, set %s" % (m["counts"]["by_label"], m["set_sha256"]))
    print("r6_critique_validation_set: OK")
    return 0


# ---------------------------------------------------------------- MG-716 (R6-142): brief-perturbation robustness
#
# Each original brief text and its frozen paraphrases (tests/r6/metamorphic/briefs) go through
# `midigenesis_ws studio song create` as prose-only briefs. `--until plan` prints no field values, so the flow runs to
# its generation plan (`--plan-out`); review restores nothing for a prose-only brief, which the harness asserts. The
# plan's tempo, metre, key and sections are read from that MGL and the genre from `result.genre.used`. Per pair
# (original, paraphrase) each field is `same` or `flip`; per stated field the plan value is checked against the
# brief's target: match, silent_default (equals the default probe's value, nothing announced) or miss. The offline arm
# is the measured path; the mock arm (authored replies = the offline plan) is a labelled pipeline check, never a model
# result. Offline; 0 USD. Contract: specs/716-*/contracts/brief-robustness-report.md.

ROBUST_SCHEMA = "mg.r6.brief_robustness/1"
ROBUST_SELFTEST = "tests/r6/metamorphic/plan_path/selftest.json"
ROBUST_SONG = "tests/fixtures/r6/main/songs/main-01.mgl"
ROBUST_SEED = "20261203"
ROBUST_PROBE_TEXT = "A song."
ROBUST_FIELDS = ["tempo", "metre", "key", "length_bars", "section_count", "section_names", "genre"]
_PC = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def key_parts(text):
    """'F# minor', 'Bb_MAJOR', 'E dorian' -> (pitch class, mode) or None."""
    m = re.match(r"^\s*([A-Ga-g])([#b]?)[\s_]+([A-Za-z]+)\s*$", text or "")
    if not m:
        return None
    pc = (_PC[m.group(1).upper()] + {"#": 1, "b": -1, "": 0}[m.group(2)]) % 12
    return [pc, m.group(3).lower()]


def section_name(label):
    """A sidecar label as the studio names it in MGL ('Verse 1' -> VERSE_1)."""
    n = re.sub(r"[^A-Z0-9]+", "_", label.upper()).strip("_")
    return n if n and not n[0].isdigit() else "S_" + n


def plan_fields(mgl, genre):
    """Fields of a generation plan MGL text."""
    f = {"tempo": None, "metre": None, "key": None, "genre": genre}
    sections = []
    for line in mgl.splitlines():
        w = line.split()
        if len(w) >= 2 and w[0] == "TEMPO":
            f["tempo"] = int(round(float(w[1])))
        elif len(w) >= 2 and w[0] == "METER":
            f["metre"] = w[1]
        elif len(w) >= 2 and w[0] == "KEY":
            f["key"] = key_parts(w[1])
        elif len(w) >= 4 and w[0] == "SECTION" and w[3] == "BARS":
            sections.append((w[1], int(w[2])))
    f["section_names"] = [n for n, _ in sections]
    f["section_count"] = len(sections)
    f["length_bars"] = sum(b for _, b in sections)
    return f


def target_fields(targets, text):
    """Target values and whether the brief text states them (sidecar `stated_in_text`)."""
    def tv(name):
        t = targets.get(name) or {}
        return t.get("value"), bool(t.get("stated_in_text"))
    tempo, st_tempo = tv("tempo_bpm")
    metre, st_metre = tv("metre")
    key, st_key = tv("key")
    length, st_length = tv("length_bars")
    sections, st_sections = tv("sections")
    genre = (targets.get("hints") or {}).get("genre")
    names = [section_name(s["name"]) for s in sections] if sections else None
    return {
        "tempo": (tempo, st_tempo), "metre": (metre, st_metre), "key": (key_parts(key) if key else None, st_key),
        "length_bars": (length, st_length), "section_count": (len(sections) if sections else None, st_sections),
        "section_names": (names, st_sections),
        # A genre hint has no stated flag: it counts as stated when the hint word is in the text.
        "genre": (genre, bool(genre) and genre.lower() in text.lower()),
    }


def same(field, a, b):
    """Clarifications Q3: exact for tempo, metre and section count; key by pitch class and mode; length within one bar;
    genre by catalog id."""
    if a is None or b is None:
        return a is None and b is None
    if field == "length_bars":
        return abs(a - b) <= 1
    if field == "genre":
        return str(a).lower().replace(" ", "_") == str(b).lower().replace(" ", "_")
    return a == b


def compare(orig, para, targets, text, defaults, announced=()):
    """One pair record's field block: verdicts against the original and checks against the targets."""
    out = {}
    tf = target_fields(targets, text)
    for field in ROBUST_FIELDS:
        target, stated = tf[field]
        o, p = orig.get(field), para.get(field)
        if not stated or target is None:
            check = "not_stated"
        elif same(field, p, target):
            check = "match"
        elif same(field, p, defaults.get(field)) and field not in announced:
            check = "silent_default"
        else:
            check = "miss"
        out[field] = {"original": o, "paraphrase": p, "target": target, "stated": stated,
                      "verdict": "same" if same(field, o, p) else "flip", "target_check": check}
    return out


def robust_report(pairs, defaults, arms, set_hash):
    totals = {f: {"flips": 0, "silent_defaults": 0, "misses": 0} for f in ROBUST_FIELDS}
    templates = {}
    for r in pairs:
        if r["arm"] != "offline" or r["parse_failure"]:
            continue
        for f, v in r["fields"].items():
            totals[f]["flips"] += v["verdict"] == "flip"
            totals[f]["silent_defaults"] += v["target_check"] == "silent_default"
            totals[f]["misses"] += v["target_check"] == "miss"
        for t in r["templates"]:
            e = templates.setdefault(t, {"pairs": 0, "flips": 0})
            e["pairs"] += 1
            e["flips"] += any(v["verdict"] == "flip" for v in r["fields"].values())
    return {"schema": ROBUST_SCHEMA, "arms": arms, "defaults": defaults, "paraphrase_set_sha256": set_hash,
            "totals": totals, "templates": templates, "pairs": sorted(pairs, key=lambda r: (r["id"], r["arm"]))}


def report_problems(rep):
    """The report check: every row labelled with its arm, only offline and mock arms, mocks never model results."""
    probs, seen = [], set()
    if rep.get("schema") != ROBUST_SCHEMA:
        probs.append("schema is not " + ROBUST_SCHEMA)
    for name, arm in (rep.get("arms") or {}).items():
        if name not in ("offline", "mock") or arm.get("label") != name or arm.get("is_model_result") is not False:
            probs.append("arm %s: label must equal the arm and is_model_result must be false" % name)
    for r in rep.get("pairs") or []:
        rid = "%s/%s" % (r.get("id"), r.get("arm"))
        if r.get("arm") not in ("offline", "mock"):
            probs.append(rid + ": provider other than offline or mock")
        if r.get("label") != r.get("arm"):
            probs.append(rid + ": row not labelled with its arm (label %r)" % r.get("label"))
        if r.get("is_model_result") is not False:
            probs.append(rid + ": is_model_result must be false")
        if r.get("arm") == "mock" and r.get("provider_is_mock") is not True:
            probs.append(rid + ": mock row whose provider is not marked is_mock")
        if rid in seen:
            probs.append(rid + ": duplicate row")
        seen.add(rid)
    return probs


def para_docs(briefs=None):
    docs = [json.loads(read_lf(REPO / PARA_DIR / ("main-%02d.json" % n)).decode("utf-8")) for n in range(1, 25)]
    return [d for d in docs if not briefs or d["brief_id"] in briefs]


def para_set_sha256():
    h = hashlib.sha256()
    for n in range(1, 25):
        h.update(read_lf(REPO / PARA_DIR / ("main-%02d.json" % n)))
    return h.hexdigest()


class Studio:
    """Runs `midigenesis_ws studio ...` with JSON out; every call gets its own --clock minute (the known duplicate
    event-id issue under equal --seed and --clock)."""

    def __init__(self, ws, work):
        self.ws, self.work, self.minute = ws, Path(work), 0

    def clock(self):
        self.minute += 1
        return "2026-12-06T%02d:%02d:00Z" % ((self.minute // 60) % 24, self.minute % 60)

    def call(self, args, studio=True):
        import subprocess
        argv = [self.ws] + (["studio"] if studio else []) + args + ["--json"]
        p = subprocess.run(argv, capture_output=True, timeout=300)
        try:
            env = json.loads(p.stdout.decode("utf-8"))
        except ValueError:
            env = None
        return p.returncode, env

    def plan(self, name, text, provider=None, project=None):
        """One flow to the generation plan: (fields or None, envelope result, error code or None)."""
        cell = self.work / name
        cell.mkdir(parents=True, exist_ok=True)
        brief = cell / "brief.json"
        brief.write_text(json.dumps({"schema": "mg.composer.brief/1", "prompt": text}), encoding="utf-8")
        args = ["song", "create", "--brief", str(brief), "--until", "generate", "--seed", ROBUST_SEED,
                "--clock", self.clock(), "--plan-out", str(cell / "plan.mgl"), "--overwrite"]
        args += ["--project", str(project)] if project else ["--input", str(REPO / ROBUST_SONG)]
        if provider:
            args += ["--provider", provider]
        code, env = self.call(args)
        res = (env or {}).get("result") or {}
        if code != 0:
            return None, res, ((env or {}).get("error") or {}).get("code") or "exit %d" % code
        if (res.get("review") or {}).get("restored"):
            raise SystemExit("harness failure: review restored %s for %s (not a prose-only brief?)"
                             % (res["review"]["restored"], name))
        mgl = (cell / "plan.mgl").read_text(encoding="utf-8")
        return plan_fields(mgl, (res.get("genre") or {}).get("used")), res, None


def robust_rows(studio, docs, arm, defaults, project=None, mock_dir=None):
    rows = []
    for d in docs:
        orig_name = "%s/%s-orig" % (arm, d["brief_id"])
        provider = None
        if arm == "mock":  # the authored reply is the offline plan of the same text
            provider = mock_provider(studio, mock_dir, d["brief_id"] + "-orig", d["original"])
        orig, ores, ofail = studio.plan(orig_name, d["original"], provider, project)
        for p in d["paraphrases"]:
            if arm == "mock":
                provider = mock_provider(studio, mock_dir, p["id"], p["text"])
            para, res, fail = studio.plan("%s/%s" % (arm, p["id"]), p["text"], provider, project)
            announced = ("genre",) if (res.get("genre") or {}).get("fallback_announced") else ()
            row = {"id": p["id"], "brief_id": d["brief_id"], "arm": arm, "label": arm, "is_model_result": False,
                   "templates": sorted(t["id"] for t in p["templates"]), "plan_source": (res.get("plan") or {}).get("source"),
                   "parse_failure": fail or (("original: " + ofail) if ofail else None), "fields": None}
            if arm == "mock":
                row["provider_is_mock"] = (res.get("provider") or {}).get("is_mock") is True
            if not row["parse_failure"]:
                row["fields"] = compare(orig, para, p["targets"], p["text"], defaults, announced)
            rows.append(row)
    return rows


def mock_provider(studio, mock_dir, name, text):
    _, res, fail = studio.plan("mock-replies/" + name, text)
    if fail:
        raise SystemExit("harness failure: no offline plan to author the mock reply for %s (%s)" % (name, fail))
    reply = (studio.work / "mock-replies" / name / "plan.mgl").read_text(encoding="utf-8")
    script = {"format": "mg.mock_script", "version": 1, "name": "robustness-" + name,
              "replies": {"format": "mg.authored_replies", "version": 1, "replies": [{"text": json.dumps({"mgl": reply})}]}}
    path = Path(mock_dir) / (name + ".mock.json")
    path.write_text(json.dumps(script, sort_keys=True), encoding="utf-8")
    return "mock:" + str(path)


def robust_run(ws, out, work, briefs, mock_briefs):
    import shutil
    work = Path(work)
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    studio = Studio(ws, work)
    probe, _, fail = studio.plan("probe", ROBUST_PROBE_TEXT)
    if fail:
        raise SystemExit("harness failure: the default probe failed (%s)" % fail)
    defaults = {f: probe[f] for f in ROBUST_FIELDS}
    docs = para_docs(briefs)
    rows = robust_rows(studio, docs, "offline", defaults)
    arms = {"offline": {"label": "offline", "is_model_result": False, "note": "measured path (offline prose parser)",
                        "texts": len(rows), "parse_failures": sum(1 for r in rows if r["parse_failure"])}}
    mdocs = para_docs(mock_briefs) if mock_briefs else []
    if mdocs:
        project, mock_dir = work / "mock-project", work / "mock-scripts"
        mock_dir.mkdir()
        texts = sum(1 + len(d["paraphrases"]) for d in mdocs)
        for args, studio_cmd in ((["import", str(REPO / ROBUST_SONG), "--into", str(project)], False),
                                 (["consent", "record", "--project", str(project), "--scope", "mock", "--i-agree"], True),
                                 (["budget", "set", "--project", str(project), "--session", "studio",
                                   "--max-requests", str(texts + 2)], True)):
            code, env = studio.call(args, studio_cmd)
            if code != 0:
                raise SystemExit("harness failure: mock arm setup %s exited %d" % (args[0:2], code))
        mrows = robust_rows(studio, mdocs, "mock", defaults, project, mock_dir)
        rows += mrows
        arms["mock"] = {"label": "mock", "is_model_result": False, "texts": len(mrows),
                        "note": "pipeline check only: authored replies equal to the offline plan; never a model result",
                        "parse_failures": sum(1 for r in mrows if r["parse_failure"])}
    rep = robust_report(rows, defaults, arms, para_set_sha256())
    probs = report_problems(rep)
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_bytes(dumps(rep))
    off = [r for r in rows if r["arm"] == "offline"]
    mock = [r for r in rows if r["arm"] == "mock"]
    print("brief robustness: %d pairs, %d flips, %d silent defaults, %d parse failures, mock rows labelled %d/%d"
          % (len(off), sum(v["flips"] for v in rep["totals"].values()),
             sum(v["silent_defaults"] for v in rep["totals"].values()),
             arms["offline"]["parse_failures"], sum(1 for r in mock if r["label"] == "mock"), len(mock)))
    for f in ROBUST_FIELDS:
        print("  %-14s %s" % (f, rep["totals"][f]))
    for p in probs:
        print("FAIL " + p)
    return 1 if probs else 0


def perfect_extraction(targets):
    """What a parser that honours every target would put in the plan (self-test input, no binary)."""
    return {f: v for f, (v, _) in target_fields(targets, "").items()}


def selftest_flips(docs, planted, tempo, comparator=compare):
    """Tempo-flip ids with the planted defect applied (planted=None: control run)."""
    defaults = {"tempo": tempo, "metre": "4/4", "key": None, "length_bars": None, "section_count": None,
                "section_names": None, "genre": None}
    flips = set()
    for d in docs:
        orig = perfect_extraction(d["paraphrases"][0]["targets"])
        for p in d["paraphrases"]:
            para = perfect_extraction(p["targets"])
            if planted and planted in [t["id"] for t in p["templates"]]:
                para["tempo"] = tempo  # the template's tempo form is ignored: the plan falls back to the default
            if comparator(orig, para, p["targets"], p["text"], defaults)["tempo"]["verdict"] == "flip":
                flips.add(p["id"])
    return flips


def robust_self_test():
    fx = json.loads(read_lf(REPO / ROBUST_SELFTEST).decode("utf-8"))
    planted, tempo, expected = fx["planted_template"], fx["planted_tempo"], set(fx["expected_tempo_flips"])
    docs = para_docs()
    probs = []
    derived = {p["id"] for d in docs for p in d["paraphrases"]
               if planted in [t["id"] for t in p["templates"]] and p["targets"]["tempo_bpm"]["stated_in_text"]
               and p["targets"]["tempo_bpm"]["value"] != tempo}
    if derived != expected:
        probs.append("fixture expected ids differ from the set: missing %s, extra %s"
                     % (sorted(derived - expected), sorted(expected - derived)))
    got = selftest_flips(docs, planted, tempo)
    if got != expected:
        probs.append("planted defect: missed %s, extra %s" % (sorted(expected - got), sorted(got - expected)))
    if selftest_flips(docs, None, tempo):
        probs.append("control run reports tempo flips without the defect")

    def blind(orig, para, targets, text, defaults):  # planted comparator break: tempo never compared
        out = compare(orig, para, targets, text, defaults)
        out["tempo"]["verdict"] = "same"
        return out
    if selftest_flips(docs, planted, tempo, blind) == expected:
        probs.append("self-test cannot fail: a comparator that ignores tempo still matched the expected ids")
    row = {"id": "x", "arm": "mock", "label": "offline", "is_model_result": False, "provider_is_mock": True}
    rep = {"schema": ROBUST_SCHEMA, "arms": {"mock": {"label": "mock", "is_model_result": False}}, "pairs": [row]}
    if not report_problems(rep):
        probs.append("an unlabelled mock row was not caught")
    if not report_problems(dict(rep, pairs=[dict(row, label="mock", arm="claude")])):
        probs.append("a row from another provider was not caught")
    if report_problems(dict(rep, pairs=[dict(row, label="mock")])):
        probs.append("a correctly labelled mock row was refused")
    print("planted template %s: %d expected tempo flips, %d reported" % (planted, len(expected), len(got)))
    for p in probs:
        print("FAIL " + p)
    if probs:
        print("brief robustness self-test: FAIL (%d)" % len(probs))
        return 1
    print("brief robustness self-test: OK")
    return 0


def robustness_main(a):
    if a.action == "self-test":
        return robust_self_test()
    if a.action == "check-report":
        if not a.report:
            raise SystemExit("check-report needs the report path")
        probs = report_problems(json.loads(Path(a.report).read_text(encoding="utf-8")))
        for p in probs:
            print("FAIL " + p)
        print("brief robustness report: " + ("FAIL (%d)" % len(probs) if probs else "OK"))
        return 1 if probs else 0
    if not (a.ws and a.out and a.work):
        raise SystemExit("run needs --ws, --out and --work")
    split = lambda s: [x for x in (s or "").split(",") if x]  # noqa: E731
    return robust_run(a.ws, a.out, a.work, split(a.briefs), split(a.mock_briefs))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="area", required=True)
    th = sub.add_parser("theory")
    th.add_argument("action", choices=["generate", "write-manifest", "check", "check-definitions", "write-v2",
                                       "check-v2"])
    th.add_argument("--split", choices=["dev", "test"])
    th.add_argument("--out")
    th.add_argument("--self-test", action="store_true")
    pa = sub.add_parser("paraphrase")
    pa.add_argument("action", choices=["write", "check-set", "check-targets", "check-typology"])
    pa.add_argument("--self-test", action="store_true")
    cr = sub.add_parser("critique")
    cr.add_argument("action", choices=["capture", "write", "check", "test"])
    cr.add_argument("--bin")
    ro = sub.add_parser("robustness")
    ro.add_argument("action", choices=["run", "check-report", "self-test"])
    ro.add_argument("report", nargs="?")
    for opt in ("--ws", "--out", "--work", "--briefs", "--mock-briefs"):
        ro.add_argument(opt)
    a = ap.parse_args(argv)
    if a.area == "critique":
        return critique_main(a.action, a.bin)
    if a.area == "robustness":
        return robustness_main(a)
    if a.area == "paraphrase":
        return paraphrase_main(a.action, a.self_test)
    if a.action == "check-definitions":
        return check_definitions(a.self_test)
    if a.action == "check-v2":
        return check_v2(a.self_test)
    if a.action == "write-v2":
        write_v2()
        return 0
    defs = definitions_sha()
    if a.action == "generate":
        if not (a.split and a.out):
            ap.error("generate needs --split and --out")
        files, _ = generate(a.split, defs)
        write_files(Path(a.out) / a.split, files)
        print("generated %d files under %s" % (len(files), Path(a.out) / a.split))
        return 0
    if a.action == "write-manifest":
        write_manifest()
        return 0
    probs = []
    if a.self_test:
        probs += self_test_check(defs)
    probs += check(REPO / FIXTURES / "dev", read_manifest(), defs)
    for p in probs[:200]:
        print("FAIL " + p)
    if probs:
        print("theory fixtures manifest: FAIL (%d)" % len(probs))
        return 1
    print("theory fixtures manifest: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
