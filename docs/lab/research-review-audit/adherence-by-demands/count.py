"""RP-363: which share of a brief's demands a recorded song meets, by number of demands. Reads only; standard library only.

  python -X utf8 -I count.py MIDIGENESIS_OUT            prints the tables and writes per-brief.csv beside this script
  python -X utf8 -I count.py MIDIGENESIS_OUT --planted  makes one demand of each brief impossible and shows what the count sees

The plan is in ../adherence-by-demands.md. Songs are not opened: the script reads the recorded adherence reports.
"""
import csv
import json
import random
import re
import sys
from collections import defaultdict
from math import comb
from pathlib import Path
from statistics import mean

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
sys.path.insert(0, str(HERE.parent))
FIELDS = {"tempo": "tempo_bpm", "metre": "metre", "key": "key", "length": "length_bars", "sections": "sections"}
STEPS = {"major": 0, "ionian": 0, "dorian": 2, "phrygian": 4, "lydian": 5, "mixolydian": 7, "minor": 9, "aeolian": 9, "locrian": 11}
FAMILY = {"major": "major", "ionian": "major", "minor": "minor", "aeolian": "minor"}


# ---- The rules, judged again from asked and found values ----

def pitch(name):
    return ("C D EF G A B".index(name[0]) + name.count("#") - name[1:].count("b")) % 12


def scale(tonic, mode):
    return {(pitch(tonic) - STEPS[mode] + s) % 12 for s in (0, 2, 4, 5, 7, 9, 11)}


def key_met(tonic, mode, found):
    """`found` is a key such as 'D major'. No mode: the tonic decides. A church mode: the same scale decides."""
    if not found or " " not in found:
        return False
    t, m = found.split()
    if mode is None:
        return pitch(t) == pitch(tonic)
    if mode in FAMILY:
        return pitch(t) == pitch(tonic) and m == FAMILY[mode]
    return scale(t, m) == scale(tonic, mode)


def judge(field, asked, found):
    if found is None:
        return False
    if field == "tempo":
        return abs(float(found) - float(asked)) <= 0.5
    if field == "length":
        return abs(float(found) - float(asked)) <= 1
    if field == "key":
        return key_met(*asked.split(), found)
    return found == asked  # metre, sections (the list of bars)


# ---- Sets 1 and 2: the 24 briefs with 3, 4 or 5 stated demands ----

def main_briefs(stated_only=True):
    out = {}
    for n in range(1, 25):
        side = json.loads((ROOT / f"tests/fixtures/r6/main/sidecars/main-{n:02d}.targets.json").read_text(encoding="utf-8"))
        asked = {f: side[k]["value"] for f, k in FIELDS.items() if side[k]["stated_in_text"] or not stated_only}
        if "sections" in asked:
            asked["sections"] = [s["bars"] for s in asked["sections"]]
        out[f"main-{n:02d}"] = asked
    return out


def found_values(report):
    song = report["score_vs_plan"]
    bars = [d["actual_bars"] for d in song["sections"].get("detail", []) if d.get("actual_bars")]
    if len(bars) != int(song["sections"]["actual"]):
        raise SystemExit("the list of sections and their number differ")
    return {"tempo": song["tempo"]["actual"], "metre": song["metre"]["actual"], "key": report["realised_key"]["key"],
            "length": song["length"]["actual"], "sections": bars}


def recorded(folder, wanted):
    """(brief, rest of the song name, report) for each recorded adherence call whose song name matches `wanted`."""
    for line in (folder / "recorded/index.jsonl").read_text(encoding="utf-8").splitlines():
        call = json.loads(line)
        argv = call["argv"]
        if "adherence" in argv and "--brief" in argv and "--score" in argv:
            if hit := re.fullmatch(wanted, argv[argv.index("--score") + 1]):
                yield hit[1], hit[2], json.loads((folder / call["path"]).read_text(encoding="utf-8"))["result"]


def grid(folder, wanted, briefs, agree):
    songs = defaultdict(dict)
    for brief, rest, report in recorded(folder, wanted):
        found = found_values(report)
        songs[brief][rest] = {f: judge(f, a, found[f]) for f, a in briefs[brief].items()}
        for f, met in songs[brief][rest].items():  # where the plan follows the brief, the recorded verdict is about the brief too
            if report["plan_vs_brief"][f]["pass"]:
                agree[report["score_vs_plan"][f]["pass"] == met] += 1
            else:
                agree["plan differs from the brief"] += 1
    return songs


# ---- Set 3: RP-031, 30 briefs with 1, 2 or 3 stated demands ----

def rp031(out, agree, spoil=False):
    import xc13_adherence as xc  # the checked reader of these scores: hash list, file names, which songs must exist
    folder = out / "rc1/round-level/xc13"
    paths = xc.check_hashes(folder)
    found = xc.locate(paths, xc.read_selection(folder, paths))["e63"]
    songs = {arm: defaultdict(dict) for arm in "ACDR"}
    for (arm, brief, seed), path in found.items():
        if arm not in songs:
            continue
        rows = {r["name"]: r for r in json.loads((folder / path).read_text(encoding="utf-8"))["result"]["attributes"]}
        asked = {n: r["stated"] for n, r in rows.items() if r["met"] is not None}
        if spoil:
            asked[spoil_name(asked)] = {"metre": "13/16", "key_tonic": "none"}[spoil_name(asked)]
        met = {}
        for name, want in asked.items():
            real = rows[name]["realised"]
            if name == "metre":
                met[name] = real == want
            elif want == "none":
                met[name] = False
            else:
                mode = rows["mode"]["stated"] if rows["mode"]["met"] is not None else None
                church = mode is not None and mode not in FAMILY
                tonic = rows["key_tonic"]["stated"]
                met[name] = key_met(tonic, mode if name == "mode" or church else None, real)
            if not spoil:
                agree[met[name] == rows[name]["met"]] += 1
        songs[arm][brief][seed] = met
    seeds = {"A": 5, "C": 5, "D": 5, "R": 1}
    return {arm: {b: s if len(s) == seeds[arm] else {} for b, s in by.items()} for arm, by in songs.items()}


def spoil_name(asked):
    return "metre" if "metre" in asked else "key_tonic"


# ---- The table ----

def brief_value(songs, only=None):
    return mean(mean(met[f] for f in met if only is None or f in only) for met in songs.values())


def interval(values):
    if len(values) < 5:
        return "not given"
    rng = random.Random(20261223)
    draws = sorted(mean(rng.choices(values, k=len(values))) for _ in range(10000))
    return f"{draws[249]:.3f} to {draws[9749]:.3f}"


def exact(k, n):
    """Clopper-Pearson 95% interval by halving."""
    def solve(tail):
        low, high = 0.0, 1.0
        for _ in range(60):
            mid = (low + high) / 2
            low, high = (mid, high) if tail(mid) < 0.025 else (low, mid)
        return low
    at_least = lambda p: sum(comb(n, i) * p**i * (1 - p)**(n - i) for i in range(k, n + 1))
    low = 0.0 if k == 0 else solve(at_least)
    high = 1.0 if k == n else 1 - solve(lambda q: sum(comb(n, i) * (1 - q)**i * q**(n - i) for i in range(0, k + 1)))
    return f"{low:.3f} to {high:.3f}"


def table(name, songs, counts, only, rows):
    print(f"\n{name}\n| Demands | Briefs | Mean share met | 95% interval | Briefs with all met in every song (95%) | {'+'.join(only)} alone |")
    print("|---|---|---|---|---|---|")
    for n in sorted(set(counts.values())):
        briefs = [b for b in counts if counts[b] == n]
        values = [brief_value(songs[b]) if songs.get(b) else 0.0 for b in briefs]
        alone = [brief_value(songs[b], only) if songs.get(b) else 0.0 for b in briefs]
        full = sum(bool(songs.get(b)) and all(all(m.values()) for m in songs[b].values()) for b in briefs)
        print(f"| {n} | {len(briefs)} | {mean(values):.3f} | {interval(values)} | {full} of {len(briefs)} ({exact(full, len(briefs))}) | {mean(alone):.3f} |")
        rows += [[name, b, n, len(songs.get(b, {})), f"{v:.4f}", f"{a:.4f}"] for b, v, a in zip(briefs, values, alone)]


def by_field(name, songs, counts):
    print(f"\n{name}: each demand, mean over the briefs that state it and have a song")
    for n in sorted(set(counts.values())):
        cells = defaultdict(list)
        for b in counts:
            if counts[b] == n and songs.get(b):
                for f in next(iter(songs[b].values())):
                    cells[f].append(mean(m[f] for m in songs[b].values()))
        print(f"  {n}: " + ", ".join(f"{f} {mean(v):.3f} ({len(v)})" for f, v in cells.items()))


def main():
    out, planted = Path(sys.argv[1]), "--planted" in sys.argv
    briefs = main_briefs()
    if planted:
        for b in briefs.values():
            b["tempo"] += 7  # the recorded songs follow the old tempo, so this demand cannot be met
    counts = {b: len(a) for b, a in briefs.items()}
    agree, agree3, rows = defaultdict(int), defaultdict(int), []
    offline = out / "rc1/offline"
    e65 = grid(offline / "E65-r2/E-65", r"(main-\d\d)-(\w+)\.mid", briefs, agree)
    e02 = grid(offline / "E02-r2/E-02", r"S\d-(main-\d\d)-full-(\d+)\.mid", briefs, agree)
    e65["main-01"].pop("none")  # one extra song without a preset, made to learn the default's name (synthwave); not a cell
    if {len(s) for s in e65.values()} != {57} or {len(s) for s in e02.values()} != {5} or len(e65) != 24 or len(e02) != 24:
        raise SystemExit("not the expected songs per brief")
    three = ("tempo", "metre", "key")
    sets = {"Set 1a, E65, default preset (synthwave)": {b: {"synthwave": s["synthwave"]} for b, s in e65.items()},
            "Set 1b, E65, the 56 other presets": {b: {p: m for p, m in s.items() if p != "synthwave"} for b, s in e65.items()},
            "Set 2, E02, full plans": e02}
    for name, songs in sets.items():
        table(name, songs, counts, three, rows)
        by_field(name, songs, counts)
    if not planted:  # added after the first run: all five targets at every level, also those the prose does not state
        whole = grid(offline / "E65-r2/E-65", r"(main-\d\d)-(synthwave)\.mid", main_briefs(False), defaultdict(int))
        by_field("Set 1a again, all five targets (added after the first run)", whole, counts)
    arms = rp031(out, agree3, planted)
    counts3 = {b: len(next(iter(s.values()))) for b, s in arms["R"].items()}
    for arm, songs in arms.items():
        table(f"Set 3, RP-031 arm {arm}, a brief without a song counts 0", songs, counts3, ("key_tonic",), rows)
        have = {b: n for b, n in counts3.items() if songs.get(b)}
        table(f"Set 3, RP-031 arm {arm}, briefs with a song only", songs, have, ("key_tonic",), rows)
        by_field(f"Set 3, arm {arm}", songs, counts3)
    print("\nagreement with the recorded verdicts, sets 1 and 2:", dict(agree), "| set 3:", dict(agree3))
    if not planted:
        with open(HERE / "per-brief.csv", "w", newline="", encoding="utf-8") as f:
            csv.writer(f, lineterminator="\n").writerows([["set", "brief", "demands", "songs", "share_met", "same_demands_share"], *rows])


if __name__ == "__main__":
    main()
