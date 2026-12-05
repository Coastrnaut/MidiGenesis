"""Tests of the MG-728 reference theory checkers; frozen with theory_reference.py.

    python -I test_theory_reference.py selftest   # hand-worked examples of the definitions -> "theory reference selftest: OK"
    python -I test_theory_reference.py dev        # the 415 development passages of MG-725 -> "theory reference: OK"
    python -I test_theory_reference.py frozen     # frozen sha256 list and clean-room scan -> "theory reference frozen: OK"
    python -I test_theory_reference.py hashes     # print the frozen-list block for the protocol (authoring only)

The worked examples below are typed from the definitions text (sections 3-12), not taken from the fixtures, so the
selftest and the dev run are two separate checks. Failures print FAIL lines and exit 1.
"""
import hashlib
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
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE))
import theory_reference as ref  # noqa: E402

FIXTURES = ROOT / "tests/r6/theory/fixtures/dev"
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
    """voices: [(name, [(tick, dur, pitch), ...])] in role order; chords: [(tick, dur, roman)] in C major."""
    out_voices = []
    for rank, (name, notes) in enumerate(voices):
        low, high = (ranges or {}).get(name, (0, 127))
        out_voices.append({"name": name, "rank": rank, "profile": "example.open", "range": [low, high],
                           "notes": [{"tick": t, "dur": d, "pitch": p} for t, d, p in notes]})
    out_chords = []
    for tick, dur, roman in chords:
        root, pcs, seventh = C_MAJOR[roman]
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
    ("11a", passage(satb((74, 72), (62, 64), (59, 60), (43, 48), start=960),
                    [(960, 960, "V"), (1920, 1920, "I")], [1920]), [cad("PAC", 1920)]),
    ("11b", passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I, [960]),
     [cad("IAC", 960, ["soprano_not_tonic"])]),
    ("11c", passage(satb((72, 71), (64, 62), (55, 55), (48, 43), start=960),
                    [(960, 960, "I"), (1920, 1920, "V")], [1920]), [cad("HC", 1920)]),
    ("11d", passage(satb((65, 64), (60, 60), (57, 55), (41, 48), start=960),
                    [(960, 960, "IV"), (1920, 1920, "I")], [1920]), [cad("PC", 1920)]),
    ("11e", passage(satb((67, 64), (59, 60), (50, 48), (43, 45), start=960),
                    [(960, 960, "V"), (1920, 1920, "vi")], [1920]), [cad("DC", 1920)]),
    ("11f", passage([("S", [(960, 960, 74), (1920, 480, 74), (2400, 1440, 72)]), ("A", halves(62, 64, start=960)),
                     ("T", halves(59, 60, start=960)), ("B", halves(43, 48, start=960))],
                    [(960, 960, "V"), (1920, 1920, "I")], [1920]), [cad("PAC", 1920)]),
    ("11g", passage(satb((72, 71), (64, 62), (55, 53), (48, 43), start=960),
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


def schema_problems(f):
    """Definitions section 15: every field with its type, the closed value sets, and the location formula."""
    problems = [k for k in FINDING_FIELDS if k not in f or not isinstance(f[k], FINDING_FIELDS[k])]
    problems += [k for k in f if k not in FINDING_FIELDS]
    if problems:
        return problems
    if f["schema"] != "mg.theory.finding/1" or f["definitions_sha256"] != ref.DEFINITIONS_SHA256:
        problems.append("schema or definitions_sha256")
    if f["rule_id"] not in {PF, PO, HO, VC, SP, RG, LT, S7, CAD, "key.estimate"}:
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


def run_cli(*args):
    proc = subprocess.run([sys.executable, "-I", str(HERE / "theory_reference.py"), *args], capture_output=True)
    return proc.returncode, proc.stdout


def selftest():
    for name, data, expected in WORKED:
        result = ref.check(data)
        got = sorted(match_key(f) for f in result["findings"] if f["rule_id"] != "key.estimate")
        want = sorted(e if e[0] == CAD else e for e in expected)
        expect(got == want, f"worked example {name}: got {got}, want {want}")
        for f in result["findings"]:
            expect(not schema_problems(f), f"worked example {name}: finding fields {schema_problems(f)}")
    for name, pitches, profile, best, r_best, second, r_second in KEY_EXAMPLES:
        notes = [(i * 480, 480, p) for i, p in enumerate(pitches[:-1])] + [(len(pitches[:-1]) * 480, 960, pitches[-1])]
        ev = ref.estimate_key(ref.load_passage(passage([("M", notes)]))["voices"], profile)
        got = ((ev["key"]["tonic_pc"], ev["key"]["mode"]), round(ev["score"], 4),
               (ev["runner_up"]["key"]["tonic_pc"], ev["runner_up"]["key"]["mode"]), round(ev["runner_up"]["score"], 4))
        expect(got == (best, r_best, second, r_second), f"key example {name}: got {got}")
    # 12a margin; 12b: F major ties C major for second place; 12c: first-place tie reported as C major, tied.
    voices = lambda pitches: ref.load_passage(passage([("M", [(i * 480, 480, p) for i, p in enumerate(pitches)])]))
    ev = ref.estimate_key(voices([60, 62, 64, 65, 67, 69, 71, 72, 72])["voices"], "kk")
    expect(round(ev["margin"], 4) == 0.1919 and not ev["tied"], f"key example 12a margin: {ev['margin']}")
    x = ref.pitch_class_vector(voices([57, 59, 60, 62, 64, 65, 67, 69, 69])["voices"])
    scores = dict(ref.key_scores(x, "temperley"))
    expect(abs(scores[(5, "major")] - scores[(0, "major")]) <= ref.TIE_TOLERANCE, "key example 12b: F/C tie")
    ev = ref.estimate_key(voices([60, 60, 60])["voices"], "temperley")
    expect(ev["key"] == {"tonic_pc": 0, "mode": "major"} and ev["tied"] and round(ev["score"], 4) == 0.4575 and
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
    data = passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I, [960])
    data["chords"][1]["roman"] = "V/V"
    na = ref.check(data)["not_applicable"]
    expect({"rule_id": CAD, "tick": 960, "reason": "unknown_chord"} in na, f"unknown chord at a phrase end: {na}")
    # Planted input defects: each is refused with the field named.
    for field, mutate in [("notes.schema", lambda d: d.update(schema="x")),
                          ("notes.voices", lambda d: d.pop("voices")),
                          ("notes.voices[0].notes[0].pitch", lambda d: d["voices"][0]["notes"][0].pop("pitch")),
                          ("notes.chords[0].roman", lambda d: d["chords"][0].pop("roman"))]:
        data = passage(satb((67, 67), (62, 64), (59, 60), (43, 48)), V_I)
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
        expect(run_cli("check", str(pathlib.Path(tmp, "missing.json")))[0] == 3, "check: io exit 3")
        expect(run_cli("nonsense")[0] == 2, "check: usage exit 2")
    print(f"worked examples {len(WORKED)}, key examples {len(KEY_EXAMPLES) + 2}")
    return finish("theory reference selftest: OK")


# ---------------------------------------------------------------------------------------------------------------------
# Development split

def key_correct(evidence, acceptable):
    """Definitions section 12: correct when the key (or any tied key) is acceptable; null only when none is."""
    if not acceptable:
        return evidence["key"] is None
    keys = evidence["tied_keys"] if evidence["tied"] else [evidence["key"]]
    return any(k in acceptable for k in keys if k is not None)


def dev():
    labels = sorted(FIXTURES.glob("*.label.json"))
    checked, mismatches = Counter(), Counter()
    key_right = Counter()
    for path in labels:
        label = json.loads(path.read_text(encoding="utf-8"))
        notes = json.loads((FIXTURES / label["files"]["notes"]).read_text(encoding="utf-8"))
        result = ref.check(notes)
        for f in result["findings"]:
            expect(not schema_problems(f), f"{label['passage_id']}: finding fields {schema_problems(f)}")
        by_rule = {}
        for f in result["findings"]:
            by_rule.setdefault(f["rule_id"], []).append(match_key(f))
        want = {}
        for e in label["expected"]:
            want.setdefault(e["rule_id"], []).append(match_key(e))
        kind = label["kind"]
        if kind in ("key", "contradiction"):
            acceptable = label["expected"][0]["evidence"]["acceptable"]
            for profile in ("kk", "temperley"):
                ok = key_correct(ref.estimate_key(ref.load_passage(notes)["voices"], profile), acceptable)
                key_right[profile] += ok
            # Key passages are reported, not a pass condition: no label depends on a profile value (definitions
            # 12.1) and key accuracy is experiment E52's measure. The result itself must be well formed.
            key_findings = [f for f in result["findings"] if f["rule_id"] == "key.estimate"]
            expect(len(key_findings) == 1 and key_findings[0]["tracks"] == list(range(len(notes["voices"]))),
                   f"{label['passage_id']}: one key.estimate over all voices")
            checked["key.estimate (reported)"] += 1
            continue
        rules = set(want) | set(label["expected_absent"]) if kind == "rule" else set(by_rule) | set(want)
        rules.discard("key.estimate")
        for rule in sorted(rules):
            got, exp = sorted(by_rule.get(rule, [])), sorted(want.get(rule, []))
            checked[rule] += 1
            if got != exp:
                mismatches[rule] += 1
                expect(False, f"{label['passage_id']} {rule}: got {got}, want {exp}")
        if kind == "rule":
            got_na = {n["rule_id"]: n["reason"] for n in result["not_applicable"] if n["tick"] is None}
            checked["not_applicable"] += 1
            if got_na != label["rules_not_applicable"]:
                mismatches["not_applicable"] += 1
                expect(False, f"{label['passage_id']}: not applicable {got_na}, want {label['rules_not_applicable']}")
    for rule in sorted(checked):
        print(f"rule {rule}: checks {checked[rule]}, mismatches {mismatches[rule]}")
    n_key = checked["key.estimate (reported)"]
    print(f"key passages correct by section 12 (reported, not a pass condition): kk {key_right['kk']}/{n_key}, "
          f"temperley {key_right['temperley']}/{n_key}")
    print(f"passages {len(labels)}")
    expect(len(labels) == 415, f"development split has {len(labels)} passages, expected 415")
    return finish("theory reference: OK")


# ---------------------------------------------------------------------------------------------------------------------
# Frozen list and clean-room scan

FORBIDDEN = ["src" + "/theory", "metric" + "_voice", "src/analysis/" + "analysis.cpp", "metric_family" + "_oracle",
             "validity" + ".py"]
NETWORK = re.compile(r"^\s*(import|from)\s+(socket|urllib|http|ssl|ftplib|smtplib|requests)\b", re.M)


def frozen_files(directory):
    """{repo-relative path: sha256} of every file under the directory, interpreter caches skipped."""
    out = {}
    for p in sorted(directory.rglob("*")):
        if p.is_file() and "__pycache__" not in p.parts and p.suffix != ".pyc":
            rel = "tests/r6/theory/reference/" + p.relative_to(directory).as_posix()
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
        problems += [f"{p.name}: imports network module" for _ in NETWORK.finditer(text)]
    return problems


def frozen():
    listed, listed_set = read_frozen_list(PROTOCOL.read_text(encoding="utf-8") if PROTOCOL.exists() else "")
    # Negative self-tests first, on a temporary copy: each planted defect must be reported with its file.
    with tempfile.TemporaryDirectory() as tmp:
        for name, plant, needle in [
                ("changed byte", lambda d: d.joinpath("theory_reference.py").write_bytes(
                    d.joinpath("theory_reference.py").read_bytes() + b"#"), "changed tests/r6/theory/reference/theory_reference.py"),
                ("added file", lambda d: d.joinpath("extra.txt").write_text("x"), "unlisted tests/r6/theory/reference/extra.txt"),
                ("removed file", lambda d: d.joinpath("test_theory_reference.py").unlink(),
                 "missing tests/r6/theory/reference/test_theory_reference.py")]:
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
