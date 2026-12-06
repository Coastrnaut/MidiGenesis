"""Tests of the reference theory checkers (MG-728; reference version 2 by MG-875); frozen with theory_reference.py.

    python -I test_theory_reference.py selftest   # hand-worked examples of the definitions -> "theory reference selftest: OK"
    python -I test_theory_reference.py dev        # 415 v1 (MG-725) and 158 v2 (MG-874) passages -> "theory reference: OK"
    python -I test_theory_reference.py frozen     # frozen sha256 list and clean-room scan -> "theory reference frozen: OK"
    python -I test_theory_reference.py hashes     # print the frozen-list block for the protocol (authoring only)

The worked examples below are typed from the definitions text (sections 3-12), not taken from the fixtures, so the
selftest and the dev run are two separate checks. Failures print FAIL lines and exit 1.
"""
import hashlib
import importlib.util
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter

sys.dont_write_bytecode = True  # never leave a cache inside the frozen directory
HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]
_spec = importlib.util.spec_from_file_location("theory_reference", HERE / "theory_reference.py")
ref = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(ref)

FIXTURES = ROOT / "tests/r6/theory/fixtures/dev"
FIXTURES_V2 = ROOT / "tests/r6/theory/fixtures-v2/dev"
PROTOCOL = ROOT / "docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md"
FAILURES = []


def expect(ok, what):
    if not ok:
        FAILURES.append(what)
        print(f"FAIL {what}")


def finish(ok_line):
    if FAILURES:
        print(f"{len(FAILURES)} failure(s)")
        return 1
    print(ok_line)
    return 0


# ---------------------------------------------------------------------------------------------------------------------
# Building passages from the definitions text

C_MAJOR = {  # roman -> (root pc, pitch classes, seventh pc) in C major
    "I": (0, [0, 4, 7], None), "ii": (2, [2, 5, 9], None), "iii": (4, [4, 7, 11], None), "IV": (5, [5, 9, 0], None),
    "V": (7, [7, 11, 2], None), "vi": (9, [9, 0, 4], None), "V7": (7, [7, 11, 2, 5], 5),
}


def T(bar, beat):
    return (bar - 1) * 1920 + int((beat - 1) * 480)


def passage(voices, chords=(), phrase_ends=(), key=None, ranges=None):
    """voices: [(name, [(tick, dur, pitch), ...])] in role order; chords: [(tick, dur, roman)] in C major, or
    [(tick, dur, roman, root_pc, pcs, seventh_pc)] given in full (then pass the key)."""
    out_voices = []
    for rank, (name, notes) in enumerate(voices):
        low, high = (ranges or {}).get(name, (0, 127))
        out_voices.append({"name": name, "rank": rank, "profile": "example.open", "range": [low, high],
                           "notes": [{"tick": t, "dur": d, "pitch": p} for t, d, p in notes]})
    out_chords = []
    for chord in chords:
        tick, dur, roman = chord[:3]
        root, pcs, seventh = chord[3:] if len(chord) == 6 else C_MAJOR[roman]
        out_chords.append({"tick": tick, "dur": dur, "roman": roman, "symbol": roman, "root_pc": root, "pcs": pcs,
                           "bass_pc": root, "seventh_pc": seventh})
    if chords and key is None:
        key = {"tonic_pc": 0, "mode": "major"}
    return {"schema": "mg.theory.notes/1", "passage_id": "selftest", "ppq": 480, "meter": [4, 4], "bars": 4,
            "voices": out_voices, "chords": out_chords, "phrase_ends": list(phrase_ends), "key": key}


def halves(*pitches, start=0, dur=960):
    """Consecutive notes of equal length (None = rest)."""
    return [(start + i * dur, dur, p) for i, p in enumerate(pitches) if p is not None]


def two(u, l, start=0, dur=960):
    return [("U", halves(*u, start=start, dur=dur)), ("L", halves(*l, start=start, dur=dur))]


def satb(s, a, t, b, start=0, dur=960):
    return [("S", halves(*s, start=start, dur=dur)), ("A", halves(*a, start=start, dur=dur)),
            ("T", halves(*t, start=start, dur=dur)), ("B", halves(*b, start=start, dur=dur))]


def cadence(s, a, t, b):
    """Section 11 examples: penultimate chord at 1:3 (2 beats), final chord at 2:1 (4 beats)."""
    return [(name, [(960, 960, p1), (1920, 1920, p2)]) for name, (p1, p2) in zip("SATB", (s, a, t, b))]


DP = "vl.dim_to_perfect_fifth"
PF, PO, HO, VC, SP, RG = ("vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer", "vl.voice_crossing",
                          "vl.spacing_upper", "vl.range")
LT, S7, CAD = "vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"
V_I = [(0, 960, "V"), (960, 960, "I")]


def cad(subtype, tick, iac=(), none=None):
    return (CAD, subtype, ("S", "B"), tick, tuple(iac), none)


# Each case: (name, passage, expected findings of every rule except key.estimate). A finding is
# (rule, subtype, voices, tick) or, for cad.type, (rule, subtype, voices, tick, iac_reason, none_reason).
WORKED = [
    ("3a", passage(two((74, 76), (67, 69))), [(PF, None, ("U", "L"), 960)]),
    ("3b", passage(two((69, 83), (62, 64))), [(PF, None, ("U", "L"), 960)]),
    ("3b-alt", passage(two((69, 76), (62, 57))), []),
    ("3c", passage(two((67, 69), (60, 76))), [(PF, None, ("U", "L"), 960)]),
    ("3d", passage(two((74, 86), (67, 79))), []),
    ("4a", passage(two((72, 74), (60, 62))), [(PO, None, ("U", "L"), 960)]),
    ("4b", passage(two((64, 79), (64, 67))), [(PO, None, ("U", "L"), 960)]),
    ("5a", passage(satb((64, 67), (60, 62), (55, 59), (48, 55))), [(HO, "octave", ("S", "B"), 960)]),
    ("5b", passage([("S", halves(67, 72)), ("A", halves(62, 64)), ("T", [(0, 1920, 55)]), ("B", halves(47, 48))]),
     []),
    ("6a", passage(two((64, 62, 60, 67), (60, 65, 67, 64), dur=480)), [(VC, None, ("U", "L"), 480)]),
    ("6b", passage(two((64, 62, 64, 67), (60, 65, 60, 64), dur=480)), []),
    ("7a", passage(satb((76,), (60,), (55,), (48,))), [(SP, None, ("S", "A"), 0)]),
    ("7b", passage(satb((72,), (60,), (55,), (48,))), []),
    ("7c", passage(satb((64,), (60,), (55,), (36,))), []),
    ("8a", passage([("U", [(T(2, 1), 960, 83), (T(2, 3), 960, 81), (T(3, 1), 960, 59)])], ranges={"U": (60, 81)}),
     [(RG, "above", ("U",), 1920), (RG, "below", ("U",), 3840)]),
    ("9a", passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I), []),
    ("9b", passage([("S", halves(71, 67)), ("A", halves(62, 64)), ("T", [(0, 1920, 55)]), ("B", halves(43, 48))],
                   V_I), [(LT, None, ("S",), 0)]),
    ("9c", passage(satb((67, 64), (59, 55), (50, 52), (43, 48)), V_I), []),
    ("9d", passage([("S", halves(67, 67)), ("A", halves(62, 64)), ("T", [(0, 1440, 59), (1440, 480, 60)]),
                    ("B", halves(43, 48))], V_I), []),
    ("9e", passage([("S", [(0, 960, 71)]), ("A", halves(62, 64)), ("T", [(0, 1920, 55)]), ("B", halves(43, 48))],
                   V_I), []),
    ("9f", passage(satb((67, 64), (59, 55), (50, 48), (43, 45)), [(0, 960, "V"), (960, 960, "vi")]),
     [(LT, None, ("A",), 0)]),
    ("10a", passage(satb((62, 64), (59, 60), (53, 52), (43, 48)), [(0, 960, "V7"), (960, 960, "I")]), []),
    ("10b", passage(satb((62, 64), (59, 60), (53, 55), (43, 48)), [(0, 960, "V7"), (960, 960, "I")]),
     [(S7, None, ("T",), 0)]),
    ("10c", passage(satb((65, 67), (59, 60), (55, 55), (50, 52)), [(0, 960, "V7"), (960, 960, "I")]), []),
    ("11a", passage(cadence((74, 72), (62, 64), (59, 60), (43, 48)),
                    [(960, 960, "V"), (1920, 1920, "I")], [1920]), [cad("PAC", 1920)]),
    ("11b", passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I, [960]),
     [cad("IAC", 960, ["soprano_not_tonic"])]),
    ("11c", passage(cadence((72, 71), (64, 62), (55, 55), (48, 43)),
                    [(960, 960, "I"), (1920, 1920, "V")], [1920]), [cad("HC", 1920)]),
    ("11d", passage(cadence((65, 64), (60, 60), (57, 55), (41, 48)),
                    [(960, 960, "IV"), (1920, 1920, "I")], [1920]), [cad("PC", 1920)]),
    ("11e", passage(cadence((67, 64), (59, 60), (50, 48), (43, 45)),
                    [(960, 960, "V"), (1920, 1920, "vi")], [1920]), [cad("DC", 1920)]),
    ("11f", passage([("S", [(960, 960, 74), (1920, 480, 74), (2400, 1440, 72)]), *cadence((74, 72), (62, 64), (59, 60), (43, 48))[1:]],
                    [(960, 960, "V"), (1920, 1920, "I")], [1920]), [cad("PAC", 1920)]),
    ("11g", passage(cadence((72, 71), (64, 62), (55, 53), (48, 43)),
                    [(960, 960, "I"), (1920, 1920, "V7")], [1920]), [cad("none", 1920, none="v7_final")]),
]

# Section 12 examples: (name, pitches in quarter notes then the last for 2 beats, profile, best, best r, runner-up, r)
KEY_EXAMPLES = [
    ("12a-kk", [60, 62, 64, 65, 67, 69, 71, 72], "kk", (0, "major"), 0.9061, (9, "minor"), 0.7142),
    ("12a-temperley", [60, 62, 64, 65, 67, 69, 71, 72], "temperley", (0, "major"), 0.8618, (5, "major"), 0.6065),
    ("12b", [57, 59, 60, 62, 64, 65, 67, 69], "temperley", (9, "minor"), 0.6490, (0, "major"), 0.6065),
    ("12d", [67, 69, 71, 72, 74, 76, 78, 79], "kk", (7, "major"), 0.9061, (4, "minor"), 0.7142),
]


def match_key(f):
    key = (f["rule_id"], f["subtype"], tuple(f["voices"]), f["tick"])
    if f["rule_id"] == CAD:
        key += (tuple(f["evidence"].get("iac_reason", [])), f["evidence"].get("none_reason"))
    return key


FINDING_FIELDS = {"schema": str, "rule_id": str, "subtype": (str, type(None)), "definitions_sha256": str,
                  "tracks": (list, type(None)), "voices": list, "bar": int, "beat": (int, float), "tick": int,
                  "severity": str, "evidence": dict, "label_source": str}
SUBTYPES = {HO: {"octave", "fifth"}, RG: {"above", "below"}, CAD: {"PAC", "IAC", "HC", "PC", "DC", "none"}}


def schema_problems(f, version=1):
    """Definitions section 15: every field with its type, the closed value sets, and the location formula."""
    problems = [k for k in FINDING_FIELDS if k not in f or not isinstance(f[k], FINDING_FIELDS[k])]
    problems += [k for k in f if k not in FINDING_FIELDS]
    if problems:
        return problems
    sha = ref.DEFINITIONS_SHA256 if version == 1 else ref.DEFINITIONS_V2_SHA256
    if f["schema"] != "mg.theory.finding/1" or f["definitions_sha256"] != sha:
        problems.append("schema or definitions_sha256")
    if f["rule_id"] not in {PF, PO, HO, VC, SP, RG, LT, S7, CAD, "key.estimate"} | ({DP} if version == 2 else set()):
        problems.append("rule_id")
    if f["subtype"] not in SUBTYPES.get(f["rule_id"], {None}):
        problems.append("subtype")
    if f["severity"] not in ("warning", "info") or f["label_source"] != "checker":
        problems.append("severity or label_source")
    if f["bar"] != f["tick"] // 1920 + 1 or f["beat"] != (f["tick"] % 1920) / 480 + 1:
        problems.append("bar/beat")
    if f["rule_id"] == CAD and not ("iac_reason" in f["evidence"] and "none_reason" in f["evidence"]):
        problems.append("cad evidence")
    return problems


def tracks_problems(f, voice_names):
    """tracks are the role-order indexes of the named voices (definitions section 15); a sep/1 line `<voice>.<k>`
    carries its source track's index (RD-V2-6)."""
    base = [v if v in voice_names else v.rsplit(".", 1)[0] for v in f["voices"]]
    return [] if f["tracks"] == [voice_names.index(v) for v in base] else ["tracks"]


def run_cli(*args):
    proc = subprocess.run([sys.executable, "-I", str(HERE / "theory_reference.py"), *args], capture_output=True)
    return proc.returncode, proc.stdout


def near(value, stated):
    """'Agrees to 4 decimals' with a value the definitions state: |x - stated| <= 5e-5."""
    return value is not None and abs(value - stated) <= 5e-5


def cross_check_worked_examples():
    """The worked examples typed here and the MG-725 we-* note lists are two transcriptions of the same text; they must
    agree on voices, notes, ranges, chord romans, roots, pitch classes, sevenths, phrase ends and key (the chord map's
    bass_pc is not compared: the bass is the sounding lowest voice, section 2; see KNOWN_FIXTURE_NOTES)."""
    def norm(d):
        return ([(v["name"], [(n["tick"], n["dur"], n["pitch"]) for n in v["notes"]], v["range"]) for v in d["voices"]],
                [(c["tick"], c["dur"], c["roman"], c["root_pc"], sorted(c["pcs"]), c["seventh_pc"]) for c in d["chords"]],
                d["phrase_ends"], d["key"] if d["chords"] else None)
    for name, data, _ in WORKED:
        path = FIXTURES / f"we-{name}.notes.json"
        expect(path.exists(), f"worked example {name}: no fixture {path.name}")
        if path.exists():
            expect(norm(data) == norm(json.loads(path.read_text(encoding="utf-8"))),
                   f"worked example {name}: the typed passage differs from {path.name}")


def findings_of(data, rule=None):
    return sorted(match_key(f) for f in ref.check(data)["findings"]
                  if f["rule_id"] != "key.estimate" and (rule is None or f["rule_id"] == rule))


def unknown_chord_cases():
    """Section 2 chord map: unknown romans, gaps, a minor v and key null (no dev passage exercises them)."""
    na = lambda data: ref.check(data)["not_applicable"]
    v_of_v = (0, 960, "V/V", 2, [2, 6, 9], None)
    data = passage(satb((67, 67), (62, 64), (57, 55), (50, 43)), [v_of_v, (960, 960, "V")], [960])
    expect({"rule_id": CAD, "tick": 960, "reason": "unknown_chord"} in na(data) and
           {"rule_id": LT, "tick": 960, "reason": "unknown_chord"} in na(data), "V/V before V: unknown_chord")
    bvii = (960, 960, "bVII", 10, [10, 2, 5], None)
    data = passage(satb((67, 65), (62, 62), (59, 58), (43, 46)), [(0, 960, "V"), bvii], [960])
    expect({"rule_id": CAD, "tick": 960, "reason": "unknown_chord"} in na(data) and not findings_of(data, CAD),
           "bVII at a phrase end: unknown_chord, no cad.type")
    gap = passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), [(0, 480, "V"), (960, 960, "I")], [960])
    expect({"rule_id": LT, "tick": 480, "reason": "unknown_chord"} in na(gap) and
           {"rule_id": LT, "tick": 960, "reason": "unknown_chord"} in na(gap) and not findings_of(gap, LT),
           "gap between V and I: both boundaries unknown_chord")
    a_minor = {"tonic_pc": 9, "mode": "minor"}
    minor_v = passage(satb((71, 72), (64, 64), (59, 57), (52, 45)),
                      [(0, 960, "v", 4, [4, 7, 11], None), (960, 960, "i", 9, [9, 0, 4], None)], [960], a_minor)
    expect({"rule_id": CAD, "tick": 960, "reason": "unknown_chord"} in na(minor_v) and not findings_of(minor_v, CAD),
           "minor v -> i: v is outside the minor vocabulary, unknown_chord")
    no_key = passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I, [960])
    no_key["key"] = None
    expect({(n["rule_id"], n["reason"]) for n in na(no_key) if n["tick"] is None} ==
           {(LT, "no_key"), (S7, "no_key"), (CAD, "no_key")}, "key null with a chord map: no_key")


def synthetic_cases():
    """Cases typed from the definitions text that catch plausible wrong readings (red-team M9)."""
    # (a) Crossing runs are over E(i, j): a crossed pair held as whole notes while a third voice moves is one element.
    data = passage([("U", [(0, 1920, 60)]), ("L", [(0, 1920, 64)]), ("X", halves(40, 41, 43, 45, dur=480))])
    expect(findings_of(data, VC) == [], "crossing: runs over E(i, j), not global onsets")
    # (b) D7 order across tonics; (c) the absolute 1e-9 tolerance.
    others = [((t, m), 0.1) for t in range(12) for m in ("major", "minor") if (t, m) not in ((9, "major"), (0, "minor"))]
    ranking, tied = ref.rank([((9, "major"), 0.5), ((0, "minor"), 0.5)] + others, "pearson")
    expect(ranking[0][0] == (0, "minor") and tied == [(0, "minor"), (9, "major")], "D7: C minor before A major")
    _, tied = ref.rank([((0, "major"), 0.5), ((1, "major"), 0.5 + 5e-10)] + others, "pearson")
    expect(len(tied) == 2, "D7: within 1e-9 is tied")
    _, tied = ref.rank([((0, "major"), 0.5), ((1, "major"), 0.5 + 2e-9)] + others, "pearson")
    expect(tied == [(1, "major")], "D7: 2e-9 apart is not tied")
    # (d) Euclidean `as`: normalised, so doubling every duration changes no distance; smallest wins; margin >= 0.
    line = [(i * 480, 480, p) for i, p in enumerate([60, 62, 64, 65, 67, 69, 71, 72, 67, 60])]
    once = ref.pitch_class_vector(ref.load_passage(passage([("M", line)]))["voices"])
    twice = [2 * v for v in once]
    d1, d2 = dict(ref.key_scores(once, "as")), dict(ref.key_scores(twice, "as"))
    expect(all(abs(d1[k] - d2[k]) <= 1e-12 for k in d1), "as: doubling durations leaves the distances unchanged")
    ev = ref.estimate_key(ref.load_passage(passage([("M", line)]))["voices"], "as")
    best = min(d1.values())
    expect(abs(ev["score"] - best) <= 1e-9 and ev["margin"] >= 0 and ev["profile_status"] == "unverified",
           "as: smallest distance wins, margin = runner-up minus best, marked unverified")
    # (e) n is the last onset in [ta, tc), not the note sounding at tc - 1 (a B begun in I and held through V).
    chords = [(0, 960, "I"), (960, 960, "V"), (1920, 960, "I")]
    data = passage([("S", [(480, 1440, 71), (1920, 960, 67)]), ("B", halves(48, 43, 48))], chords)
    expect(findings_of(data, LT) == [], "leading tone: n has its onset in the dominant span")
    # (f) The window [tc, tc + 480] is closed: a rest exactly at tc + 480 ends the line; held through it is a finding.
    data = passage([("S", [(0, 1440, 71)]), ("B", halves(43, 48))], V_I)
    expect(findings_of(data, LT) == [], "leading tone: rest at tc + 480 ends the line")
    data = passage([("S", [(0, 1920, 71)]), ("B", halves(43, 48))], V_I)
    expect(findings_of(data, LT) == [(LT, None, ("S",), 0)], "leading tone: held through the window is a finding")
    # (g) A leading tone begun in V and held across V -> V7 into I: no onset in the V7 span, nothing is checked.
    chords = [(0, 960, "V"), (960, 960, "V7"), (1920, 960, "I")]
    data = passage([("S", [(0, 1920, 71), (1920, 960, 67)]), ("B", [(0, 1920, 43), (1920, 960, 48)])], chords)
    expect(findings_of(data, LT) == [], "leading tone: held across V -> V7, no onset at the change")
    # (h) Inner-voice exception into i in minor; it never applies to the bass.
    a_minor = {"tonic_pc": 9, "mode": "minor"}
    v_i = [(0, 960, "V", 4, [4, 8, 11], None), (960, 960, "i", 9, [9, 0, 4], None)]
    inner = passage(satb((71, 72), (68, 64), (64, 64), (40, 45)), v_i, key=a_minor)
    expect(findings_of(inner) == [], f"leading tone: inner voice down to degree 5 in minor: {findings_of(inner)}")
    bass = passage(satb((71, 72), (64, 64), (59, 57), (44, 40)), v_i, key=a_minor)
    expect(findings_of(bass) == [(LT, None, ("B",), 0)], f"leading tone: the bass gets no exception: {findings_of(bass)}")


def v2_cases():
    """Reference version 2 (MG-875): cases typed from theory-definitions-v2.md V5-V13. Returns the case count."""
    def f2(data, rule=None, performed=False):
        return sorted(match_key(f) for f in ref.check(data, version=2, performed=performed)["findings"]
                      if f["rule_id"] != "key.estimate" and (rule is None or f["rule_id"] == rule))
    cases = 0

    def case(ok, what):
        nonlocal cases
        cases += 1
        expect(ok, f"v2 {what}")
    # V5: the note sounding at tc - 1, whatever its onset (version 1 checks only onsets inside the ending span).
    iii_v_i = [(0, 960, "iii"), (960, 960, "V"), (1920, 960, "I")]
    data = passage([("S", [(0, 1920, 71), (1920, 960, 67)]), ("B", halves(52, 43, 48))], iii_v_i)
    case(f2(data, LT) == [(LT, None, ("S",), 0)] and findings_of(data, LT) == [], "V5 leading tone held from iii")
    ii_v7_i = [(0, 960, "ii"), (960, 960, "V7"), (1920, 960, "I")]
    for last, want in ((67, [(S7, None, ("S",), 0)]), (64, [])):
        data = passage([("S", [(0, 1920, 65), (1920, 960, last)]), ("B", halves(50, 43, 48))], ii_v7_i)
        case(f2(data, S7) == want, f"V5 prepared seventh into {last}")
    # V6: persistence of at least one beat; a crossed whole note equals four re-struck quarters.
    whole = passage([("U", [(0, 1920, 64)]), ("L", [(0, 1920, 67)])])
    struck = passage(two((64,) * 4, (67,) * 4, dur=480))
    ev = [f["evidence"] for f in ref.check(whole, version=2)["findings"] if f["rule_id"] == VC]
    case(f2(whole, VC) == f2(struck, VC) == [(VC, None, ("U", "L"), 0)] and ev and ev[0]["persistence_ticks"] == 1920
         and findings_of(whole, VC) == [], "V6 whole note and re-struck quarters")
    short = passage([("U", [(0, 240, 64), (240, 240, 69)]), ("L", [(0, 480, 67)])])
    case(f2(short, VC) == [], "V6 one onset inverted for an eighth")
    # V7: sep/1 splits an overlapping pad track; pop melody findings have severity info.
    pad = passage([("M", [(0, 1920, 60)]), ("C1", [(0, 1920, 64), (0, 1920, 67)]), ("Bs", [(0, 1920, 36)])])
    result = ref.check(pad, version=2)
    cross = [f for f in result["findings"] if f["rule_id"] == VC]
    case(len(cross) == 1 and cross[0]["voices"] == ["M", "C1.1"] and cross[0]["tracks"] == [0, 1] and
         cross[0]["severity"] == "info" and cross[0]["evidence"]["separation"] == "sep/1", f"V7 sep/1 {cross}")
    try:
        ref.check(pad)
        case(False, "V7 version 1 refuses overlapping notes")
    except ref.InputError:
        case(True, "V7 version 1 refuses overlapping notes")
    pop = passage([("M", halves(71, 67)), ("C1", halves(62, 64)), ("Bs", halves(43, 48))], V_I)
    lt = [f for f in ref.check(pop, version=2)["findings"] if f["rule_id"] == LT]
    case(len(lt) == 1 and lt[0]["severity"] == "info", "V7 leading tone on the pop melody is info")
    # V8: one non-chord tone between n and the resolution; a tendency tone left inside the span.
    bass = ("B", halves(43, 48))
    for name, line, want in [
            ("retardation", [(0, 1200, 71), (1200, 720, 72)], []),
            ("appoggiatura (non-chord tone)", [(0, 960, 71), (960, 240, 74), (1200, 720, 72)], []),
            ("leap to a chord tone first", [(0, 960, 71), (960, 240, 76), (1200, 720, 72)], [(LT, None, ("S",), 0)])]:
        case(f2(passage([("S", line), bass], V_I), LT) == want, f"V8 {name}")
    v7_i = [(0, 960, "V7"), (960, 960, "I")]
    data = passage([("S", [(0, 1200, 65), (1200, 720, 64)]), bass], v7_i)
    case(f2(data, S7) == [], "V8 suspended seventh")
    data = passage([("S", [(0, 960, 71), (960, 960, 69), (1920, 1920, 67)]), ("B", [(0, 1920, 43), (1920, 1920, 48)])],
                   [(0, 1920, "V"), (1920, 1920, "I")])
    case(f2(data, LT) == [(LT, None, ("S",), 0)] and findings_of(data, LT) == [], "V8 leading tone passing away")
    # V11: diminished to perfect fifth in similar motion, not in contrary motion.
    case(f2(passage(two((77, 79), (71, 72))), DP) == [(DP, None, ("U", "L"), 960)], "V11 similar")
    case(f2(passage(two((77, 79), (71, 60))), DP) == [], "V11 contrary")
    # V13: pre/1 bridges a short rest (so D5 sees a transition), snaps near-grid ticks, and keeps off-grid notes as
    # diagnostics.
    gap = passage([("U", [(10, 890, 74), (975, 945, 76)]), ("L", halves(67, 69))])
    case(f2(gap, PF) == [] and f2(gap, PF, performed=True) == [(PF, None, ("U", "L"), 960)], "V13 snap and bridge")
    off = passage([("U", [(1000, 400, 90)])], ranges={"U": (60, 81)})
    result = ref.check(off, version=2, performed=True)
    case(result["preprocessing"] == "pre/1" and not [f for f in result["findings"] if f["rule_id"] == RG] and
         {"tick": 1000, "voices": ["U"], "reason": "off_grid"} in result["diagnostics"] and
         any(d.get("rule_id") == RG for d in result["diagnostics"]), "V13 off-grid note gives diagnostics")
    # Result fields and command line.
    result = ref.check(WORKED[0][1], version=2)
    case(result["definitions_version"] == 2 and result["definitions_sha256"] == ref.DEFINITIONS_V2_SHA256 and
         all(not schema_problems(f, 2) for f in result["findings"]) and "definitions_version" not in
         ref.check(WORKED[0][1]), "version 2 result fields; version 1 unchanged")
    with tempfile.TemporaryDirectory() as tmp:
        good = pathlib.Path(tmp, "good.json")
        good.write_text(json.dumps(WORKED[0][1]), encoding="utf-8")
        case(run_cli("check", str(good), "--performed")[0] == 2 and
             run_cli("check", str(good), "--definitions", "2", "--performed")[0] == 0, "--performed needs version 2")
    return cases


def _set(path, value):
    def apply(d):
        target = d
        for k in path[:-1]:
            target = target[k]
        target[path[-1]] = value
    return apply


INPUT_DEFECTS = [
    ("notes.schema", _set(["schema"], "x")),
    ("notes.voices", lambda d: d.pop("voices")),
    ("notes.voices", _set(["voices"], [])),
    ("notes.voices[0].notes[0].pitch", lambda d: d["voices"][0]["notes"][0].pop("pitch")),
    ("notes.chords[0].roman", lambda d: d["chords"][0].pop("roman")),
    ("notes.ppq", _set(["ppq"], 960)),
    ("notes.meter", _set(["meter"], [3, 4])),
    ("notes.voices[0].notes[0].tick", _set(["voices", 0, "notes", 0, "tick"], -1)),
    ("notes.voices[0].notes[0].dur", _set(["voices", 0, "notes", 0, "dur"], 0)),
    ("notes.voices[0].notes[0].pitch", _set(["voices", 0, "notes", 0, "pitch"], 128)),
    ("notes.voices[0].notes[1].tick", _set(["voices", 0, "notes", 1, "tick"], 480)),
    ("notes.voices[1].name", _set(["voices", 1, "name"], "S")),
    ("notes.voices[0].range", _set(["voices", 0, "range"], [80, 60])),
    ("notes.chords[1].tick", _set(["chords", 1, "tick"], 480)),
    ("notes.phrase_ends[0]", _set(["phrase_ends", 0], 480)),
    ("notes.key.mode", _set(["key", "mode"], "dorian")),
    ("notes.voices[0].notes[0].tick", _set(["voices", 0, "notes", 0, "tick"], 0.5)),
]


def selftest():
    for name, data, expected in WORKED:
        result = ref.check(data)
        got = sorted(match_key(f) for f in result["findings"] if f["rule_id"] != "key.estimate")
        want = sorted(e if e[0] == CAD else e for e in expected)
        expect(got == want, f"worked example {name}: got {got}, want {want}")
        names = [v["name"] for v in data["voices"]]
        for f in result["findings"]:
            bad = schema_problems(f) or tracks_problems(f, names)
            expect(not bad, f"worked example {name}: finding fields {bad}")
    cross_check_worked_examples()
    for name, pitches, profile, best, r_best, second, r_second in KEY_EXAMPLES:
        notes = [(i * 480, 480, p) for i, p in enumerate(pitches[:-1])] + [(len(pitches[:-1]) * 480, 960, pitches[-1])]
        ev = ref.estimate_key(ref.load_passage(passage([("M", notes)]))["voices"], profile)
        got = ((ev["key"]["tonic_pc"], ev["key"]["mode"]),
               (ev["runner_up"]["key"]["tonic_pc"], ev["runner_up"]["key"]["mode"]))
        expect(got == (best, second) and near(ev["score"], r_best) and near(ev["runner_up"]["score"], r_second),
               f"key example {name}: got {got}, {ev['score']}, {ev['runner_up']['score']}")
    # 12a margin; 12b: F major ties C major for second place; 12c: first-place tie reported as C major, tied.
    voices = lambda pitches: ref.load_passage(passage([("M", [(i * 480, 480, p) for i, p in enumerate(pitches)])]))
    ev = ref.estimate_key(voices([60, 62, 64, 65, 67, 69, 71, 72, 72])["voices"], "kk")
    expect(near(ev["margin"], 0.1919) and not ev["tied"], f"key example 12a margin: {ev['margin']}")
    x = ref.pitch_class_vector(voices([57, 59, 60, 62, 64, 65, 67, 69, 69])["voices"])
    scores = dict(ref.key_scores(x, "temperley"))
    expect(abs(scores[(5, "major")] - scores[(0, "major")]) <= ref.TIE_TOLERANCE, "key example 12b: F/C tie")
    ev = ref.estimate_key(voices([60, 60, 60])["voices"], "temperley")
    expect(ev["key"] == {"tonic_pc": 0, "mode": "major"} and ev["tied"] and near(ev["score"], 0.4575) and
           ev["tied_keys"] == [{"tonic_pc": 0, "mode": "major"}, {"tonic_pc": 0, "mode": "minor"}],
           f"key example 12c: {ev}")
    # D7: empty and flat input give key null with a reason.
    ev = ref.estimate_key(voices([])["voices"])
    expect(ev["key"] is None and ev["reason"] == "empty", "D7 empty passage")
    ev = ref.estimate_key(voices(list(range(60, 72)))["voices"])
    expect(ev["key"] is None and ev["reason"] == "flat_distribution", "D7 flat distribution")
    # Not-applicable reporting (rule level) and an unknown roman at a phrase end (location level).
    na = ref.check(passage(two((60,), (48,))))["not_applicable"]
    expect({(n["rule_id"], n["reason"]) for n in na} ==
           {(LT, "no_chord_map"), (S7, "no_chord_map"), (CAD, "no_chord_map"), (SP, "no_upper_pair")}, f"no chord map: {na}")
    unknown_chord_cases()
    synthetic_cases()
    n_v2 = v2_cases()
    # Planted input defects (scope of definitions section 2): each is refused with the field named.
    for field, mutate in INPUT_DEFECTS:
        data = passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I, [960])
        mutate(data)
        try:
            ref.check(data)
            expect(False, f"planted defect {field} was accepted")
        except ref.InputError as exc:
            expect(str(exc).startswith(field), f"planted defect {field}: message {exc}")
    # Command line: exit codes of the R6-061 table, and byte-identical output on a repeat (FR-010).
    with tempfile.TemporaryDirectory() as tmp:
        good, bad = pathlib.Path(tmp, "good.json"), pathlib.Path(tmp, "bad.json")
        good.write_text(json.dumps(WORKED[0][1]), encoding="utf-8")
        bad.write_text(json.dumps({"schema": "x"}), encoding="utf-8")
        first, second = run_cli("check", str(good)), run_cli("check", str(good))
        expect(first[0] == 0 and first == second, "check: exit 0 and byte-identical repeat")
        expect(run_cli("check", str(bad))[0] == 5, "check: validation exit 5")
        bad.write_text("[1, 2", encoding="utf-8")
        expect(run_cli("check", str(bad))[0] == 5, "check: invalid JSON exit 5")
        expect(run_cli("check", str(pathlib.Path(tmp, "missing.json")))[0] == 3, "check: io exit 3")
        expect(run_cli("nonsense")[0] == 2, "check: usage exit 2")
    print(f"worked examples {len(WORKED)} (cross-checked with the we-* note lists), key examples "
          f"{len(KEY_EXAMPLES) + 2}, input defects {len(INPUT_DEFECTS)}, version 2 cases {n_v2}")
    return finish("theory reference selftest: OK")


# ---------------------------------------------------------------------------------------------------------------------
# Development split

def key_correct(evidence, acceptable):
    """Definitions section 12: correct when the key (or any tied key) is acceptable; null only when none is."""
    if not acceptable:
        return evidence["key"] is None
    keys = evidence["tied_keys"] if evidence["tied"] else [evidence["key"]]
    return any(k in acceptable for k in keys if k is not None)


# Label defects excluded from scoring, per definitions version: {passage id: {rule: deciding sentence}} (adjudication
# rows in the protocol). Pass = 0 mismatches outside this list. Version 1: empty at the freeze. Version 2: relabelled
# version 1 passages whose labels (MG-874 C2) kept the version 1 verdict where a version 2 rule changes it.
V6_TEXT = ("V6: a run is a finding when it has at least two inverted onsets (D1) or the pair stays inverted for at "
           "least one beat (adjudication row B1; V6 also says hn.crossing_one_onset stays a negative)")
V8_TEXT = ("V8 item 2: a tendency tone left inside the ending span is checked from its last onset; item 1: at most one "
           "note between, a non-chord tone (adjudication row B2)")
KNOWN_LABEL_DEFECTS = {1: {}, 2: {
    **{p: {VC: V6_TEXT} for p in ("we-3c", "we-6b", "hn.crossing_one_onset-chorale-k01min-0087",
                                  "hn.crossing_one_onset-chorale-k04min-0093",
                                  "hn.crossing_one_onset-two_voice-k00maj-0084",
                                  "hn.crossing_one_onset-two_voice-k03maj-0090")},
    **{p: {LT: V8_TEXT} for p in ("cd.pac_appoggiatura-pop-k04min-0201", "hn.cadence_v_departure-pop-k03maj-0210",
                                  "hn.contrary_octaves-pop-k03min-0043", "hn.hidden_inner-pop-k05min-0071",
                                  "hn.hidden_upper_step-pop-k03maj-0066", "hn.lt_line_ends-pop-k02maj-0160",
                                  "hn.lt_non_dominant-pop-k07maj-0163", "hn.range_on_bound-chorale-k03min-0139",
                                  "hn.seventh_held_chord_tone-chorale-k00maj-0180",
                                  "hn.seventh_held_chord_tone-chorale-k01min-0183",
                                  "hn.seventh_held_chord_tone-chorale-k03maj-0186",
                                  "hn.spacing_bass_pair-pop-k05min-0119", "hn.spacing_exact_octave-pop-k03maj-0114",
                                  "hn.spacing_exact_octave-pop-k05maj-0118")},
    "hn.seventh_held_chord_tone-chorale-k04min-0189": {S7: V8_TEXT},
}}
# Fixture defects that do not change a score here (still scored), per definitions version. MG-874 fixed both version 1
# notes in version 2 (C3 we-10c notes, C2 hard-negative labels); the frozen version 1 files still carry them.
KNOWN_FIXTURE_NOTES = {
    1: {"we-10c": "chord map bass_pc 7 and 0 contradict the sounding bass D3 (50) and E3 (52) of definitions example "
                  "10c (V4/3 -> I6); the reference reads the sounding lowest voice (section 2), so the score is "
                  "unaffected; fixed in version 2 (MG-874 C3)",
        "hn.cadence_*": "the 12 cadence hard negatives list cad.type in both expected and expected_absent; a rule in "
                        "expected is scored by expected only (contract reading B4); fixed in version 2 (MG-874 C2)"},
    2: {},
}
# Version 2 worked examples score the rule set of their definitions section (theory-definitions-v2.md V2).
FAMILY = {**{str(s): {PF, PO, HO, VC, SP, RG, LT, S7} for s in range(3, 11)}, "11": {CAD}, "12": set()}


def dev():
    checked, mismatches, key_right, counts = Counter(), Counter(), Counter(), {}
    for version, folder in ((1, FIXTURES), (2, FIXTURES_V2)):
        labels = sorted(folder.glob("*.label.json"))
        counts[version] = len(labels)
        for path in labels:
            dev_passage(version, folder, json.loads(path.read_text(encoding="utf-8")), checked, mismatches, key_right)
    for rule in sorted(checked):
        print(f"rule {rule}: checks {checked[rule]}, mismatches {mismatches[rule]}")
    n_key = checked["v1 key.estimate (reported)"]
    print(f"key passages correct by section 12 (reported, not a pass condition): kk {key_right['kk']}/{n_key}, "
          f"temperley {key_right['temperley']}/{n_key}")
    for group in sorted({k[0] for k in key_right if isinstance(k, tuple)}):
        n = key_right[(group, "n")]
        print(f"  {group}: kk {key_right[(group, 'kk')]}/{n}, temperley {key_right[(group, 'temperley')]}/{n}")
    for version in (1, 2):
        n_defects = sum(len(r) for r in KNOWN_LABEL_DEFECTS[version].values())
        print(f"v{version}: known label defects excluded {n_defects}; fixture notes recorded "
              f"{len(KNOWN_FIXTURE_NOTES[version])}")
    print(f"passages v1 {counts[1]}, v2 {counts[2]}")
    expect(counts[1] == 415, f"version 1 development split has {counts[1]} passages, expected 415")
    manifest = json.loads((FIXTURES_V2.parent / "manifest.json").read_text(encoding="utf-8"))
    expect(counts[2] == manifest["counts"]["labels"] == 158, f"version 2 development split has {counts[2]} passages")
    expect(manifest["definitions"]["v2"]["sha256"] == ref.DEFINITIONS_V2_SHA256, "version 2 manifest definitions sha256")
    return finish("theory reference: OK")


def dev_passage(version, folder, label, checked, mismatches, key_right):
    """Score one development passage with its definitions version (contracts of MG-728 and MG-875)."""
    tag = f"v{version} "
    excluded = KNOWN_LABEL_DEFECTS[version].get(label["passage_id"], {})
    notes = json.loads((folder / label["files"]["notes"]).read_text(encoding="utf-8"))
    result = ref.check(notes, version=version)
    names = [v["name"] for v in notes["voices"]]
    for f in result["findings"]:
        bad = schema_problems(f, version) or tracks_problems(f, names)
        expect(not bad, f"{label['passage_id']}: finding fields {bad}")
    by_rule = {}
    for f in result["findings"]:
        by_rule.setdefault(f["rule_id"], []).append(match_key(f))
    want = {}
    for e in label["expected"]:
        want.setdefault(e["rule_id"], []).append(match_key(e))
    kind = label["kind"]
    if kind in ("key", "contradiction"):
        acceptable = label["expected"][0]["evidence"]["acceptable"]
        construction = label["construction"]
        group = construction.get("key_class") or construction.get("case")
        for profile in ("kk", "temperley"):
            ok = key_correct(ref.estimate_key(ref.load_passage(notes)["voices"], profile), acceptable)
            key_right[profile] += ok
            key_right[(group, profile)] += ok
            key_right[(group, "n")] += profile == "kk"
        # Key passages are reported, not a pass condition: no label depends on a profile value (definitions
        # 12.1) and key accuracy is experiment E52's measure. The result itself must be well formed.
        key_findings = [f for f in result["findings"] if f["rule_id"] == "key.estimate"]
        expect(len(key_findings) == 1 and key_findings[0]["tracks"] == list(range(len(notes["voices"]))),
               f"{label['passage_id']}: one key.estimate over all voices")
        checked[tag + "key.estimate (reported)"] += 1
        return
    # A rule in `expected` is scored by `expected` only; `expected_absent` adds the rules that must stay silent
    # (contract reading B4: the version 1 cadence hard negatives list cad.type in both). Version 1 worked
    # examples: every rule. Version 2 (V2 and "Labels of new passages"): worked examples their family, new
    # passages their `scored_rules`.
    absent = set(label["expected_absent"])
    if "scored_rules" in label:
        rules = set(label["scored_rules"])
    elif kind == "rule":
        rules = set(want) | absent
    elif version == 2:
        rules = FAMILY[re.match(r"we-(\d+)", label["passage_id"]).group(1)]
    else:
        rules = set(by_rule) | set(want) | absent
    rules = rules - {"key.estimate"}
    checked[tag + "excluded (known label defect)"] += len(rules & set(excluded))
    for rule in sorted(rules & set(excluded)):  # an entry that no longer differs is stale
        expect(sorted(by_rule.get(rule, [])) != sorted(want.get(rule, [])),
               f"v{version} {label['passage_id']} {rule}: known label defect agrees with the label (stale entry)")
    for rule in sorted(rules - set(excluded)):
        got, exp = sorted(by_rule.get(rule, [])), sorted(want.get(rule, []))
        checked[tag + rule] += 1
        if got != exp:
            mismatches[tag + rule] += 1
            expect(False, f"v{version} {label['passage_id']} {rule}: got {got}, want {exp}")
    if kind == "rule" or version == 2:
        got_na = {n["rule_id"]: n["reason"] for n in result["not_applicable"] if n["tick"] is None}
        checked[tag + "not_applicable"] += 1
        if got_na != label["rules_not_applicable"]:
            mismatches[tag + "not_applicable"] += 1
            expect(False, f"v{version} {label['passage_id']}: not applicable {got_na}, "
                          f"want {label['rules_not_applicable']}")


# ---------------------------------------------------------------------------------------------------------------------
# Frozen list and clean-room scan

# Path names and imports the reference must never use (built by concatenation so this file does not name them).
FORBIDDEN = ["src" + "/theory", "metric" + "_voice", "src/analysis/" + "analysis.cpp", "metric_family" + "_oracle",
             "validity" + ".py", "stats" + ".py", "import " + "validity", "from " + "validity", "import " + "stats",
             "from " + "stats", "sys" + ".path", "eng-support" + "/theory-definitions", "mg725" + "-redteam",
             "tests" + "/oracles"]
# Any other path under the experiments folder (the reference's own folder is allowed).
OTHER_EXPERIMENTS = re.compile("scripts" + r"/experiments/(?!theory_reference/)")
# Repository-relative folder of the frozen files (derived, so this file does not name its own path).
PREFIX = HERE.relative_to(ROOT).as_posix() + "/"
# MG-875: the own folder followed by a `..` segment leaves it (for example <own folder>/../corpus.py).
ESCAPE = re.compile(re.escape(PREFIX) + r"(?:[^\s\"'`]*/)?\.\.(?=/|[\s\"'`]|$)", re.M)
NETWORK = re.compile(r"^\s*(import|from)\s+(socket|urllib|http|ssl|ftplib|smtplib|requests)\b", re.M)


def frozen_files(directory):
    """{repo-relative path: sha256} of every file under the directory, interpreter caches skipped."""
    out = {}
    for p in sorted(directory.rglob("*")):
        if p.is_file() and "__pycache__" not in p.parts and p.suffix != ".pyc":
            rel = PREFIX + p.relative_to(directory).as_posix()
            out[rel] = hashlib.sha256(p.read_bytes()).hexdigest()
    return out


def set_hash(files):
    return hashlib.sha256("".join(f"{p} {h}\n" for p, h in sorted(files.items())).encode()).hexdigest()


def read_frozen_list(text):
    """The fenced block under '## Frozen hashes' of the protocol: '<sha256>  <path>' lines and 'set <sha256>'."""
    section = text.split("## Frozen hashes", 1)[1] if "## Frozen hashes" in text else ""
    block = section.split("```", 2)[1] if section.count("```") >= 2 else ""
    files, total = {}, None
    for line in block.replace("\r\n", "\n").splitlines():
        parts = line.split()
        if len(parts) == 2 and parts[0] == "set":
            total = parts[1]
        elif len(parts) == 2:
            files[parts[1]] = parts[0]
    return files, total


def frozen_problems(directory, listed, listed_set):
    actual = frozen_files(directory)
    problems = [f"changed {p}" for p in sorted(listed) if p in actual and actual[p] != listed[p]]
    problems += [f"missing {p}" for p in sorted(listed) if p not in actual]
    problems += [f"unlisted {p}" for p in sorted(actual) if p not in listed]
    if not listed or listed_set != set_hash(listed):
        problems.append("set hash")
    return problems


def scan_problems(directory):
    problems = []
    for p in sorted(directory.rglob("*.py")):
        text = p.read_text(encoding="utf-8")
        problems += [f"{p.name}: names {frag}" for frag in FORBIDDEN if frag in text]
        problems += [f"{p.name}: names another experiments path" for _ in OTHER_EXPERIMENTS.finditer(text)]
        problems += [f"{p.name}: {m.group(0)} escapes the reference folder" for m in ESCAPE.finditer(text)]
        problems += [f"{p.name}: imports network module" for _ in NETWORK.finditer(text)]
    return problems


def frozen():
    listed, listed_set = read_frozen_list(PROTOCOL.read_text(encoding="utf-8") if PROTOCOL.exists() else "")
    # Negative self-tests first, on a temporary copy: each planted defect must be reported with its file.
    with tempfile.TemporaryDirectory() as tmp:
        for name, plant, needle in [
                ("changed byte", lambda d: d.joinpath("theory_reference.py").write_bytes(
                    d.joinpath("theory_reference.py").read_bytes() + b"#"), "changed " + PREFIX + "theory_reference.py"),
                ("added file", lambda d: d.joinpath("extra.txt").write_text("x"), "unlisted " + PREFIX + "extra.txt"),
                ("removed file", lambda d: d.joinpath("test_theory_reference.py").unlink(),
                 "missing " + PREFIX + "test_theory_reference.py")]:
            copy = pathlib.Path(tmp, name.replace(" ", "_"))
            shutil.copytree(HERE, copy, ignore=shutil.ignore_patterns("__pycache__"))
            plant(copy)
            expect(needle in frozen_problems(copy, listed, listed_set), f"frozen self-test {name} not detected")
        copy = pathlib.Path(tmp, "forbidden")
        shutil.copytree(HERE, copy, ignore=shutil.ignore_patterns("__pycache__"))
        copy.joinpath("theory_reference.py").write_text("# see " + FORBIDDEN[0] + "/x.cpp\nimport socket\n")
        found = scan_problems(copy)
        expect(any(FORBIDDEN[0] in p for p in found) and any("network" in p for p in found),
               "clean-room self-test: planted forbidden path or network import not detected")
        copy.joinpath("theory_reference.py").write_text("# " + PREFIX + "x.py\n")
        expect(not scan_problems(copy), "clean-room self-test: the reference's own folder was refused")
        copy.joinpath("theory_reference.py").write_text("# " + "scripts" + "/experiments/corpus.py\n")
        expect(any("another experiments path" in p for p in scan_problems(copy)),
               "clean-room self-test: another experiments path not detected")
        # MG-875: a path that enters the own folder and leaves it again by `..` is another experiments path.
        copy.joinpath("theory_reference.py").write_text("# " + PREFIX + ".." + "/corpus.py\n")
        expect(any("escapes the reference folder" in p for p in scan_problems(copy)),
               "clean-room self-test: a .. escape from the reference folder not detected")
    for problem in frozen_problems(HERE, listed, listed_set):
        expect(False, f"frozen: {problem}")
    for problem in scan_problems(HERE):
        expect(False, f"clean-room: {problem}")
    print(f"frozen files {len(listed)}")
    return finish("theory reference frozen: OK")


def hashes():
    files = frozen_files(HERE)
    for p, h in sorted(files.items()):
        print(f"{h}  {p}")
    print(f"set {set_hash(files)}")
    return 0


if __name__ == "__main__":
    modes = {"selftest": selftest, "dev": dev, "frozen": frozen, "hashes": hashes}
    if len(sys.argv) != 2 or sys.argv[1] not in modes:
        print(f"usage: test_theory_reference.py {'|'.join(modes)}", file=sys.stderr)
        sys.exit(2)
    sys.exit(modes[sys.argv[1]]())
