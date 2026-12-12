"""XC-13: RP-031's adherence values, the three registered comparisons and the tables T1-T7. Python standard library only.

  python -I xc13_adherence.py cells MIDIGENESIS_OUT        writes xc13-cells.csv: which cell has a plan (reads no score)
  python -I xc13_adherence.py run SCORES OUT [--not-realised FILE]
  python -I xc13_adherence.py --selftest                   made-up data in a temporary folder, answers worked by hand

`run` checks the hash list and that every score is there. If one file is missing or differs, it stops before reading a score.
Then it writes to OUT: values.csv, diffs-C-X-itt.json and -pp.json, stats/ (parameters, frozen outputs, run log), tables.md.
FILE lists the songs that really did not realise, one `arm/brief/seed` per line, taken by a person from the compile log.
The reported statistics come from the frozen `studio stats`. This script's own p and Holm values only check them.

Definitions: rulings-2026-12-10.md sections 182, 186, 188, 195 and 198, and trackA-commands.md section 6.1. Nothing is decided here.
"""
import contextlib
import csv
import hashlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from decimal import ROUND_HALF_UP, Decimal
from fractions import Fraction
from itertools import combinations_with_replacement
from pathlib import Path
from statistics import median, stdev

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(HERE / "trackA-scripts"), str(ROOT / "scripts" / "experiments")]
import stats  # the checked twin of `studio stats`; used here only to check the shift's interval
import ta_paid  # the pinned script that writes the differences files

PROGRAM = "C:/GIT/MidiGenesis-tmp/research-studio-3190b5597/midigenesis_ws.exe"
PROGRAM_SHA256 = "5d935f57bd2d9e8b8a1bfbce4ee79f7b82c4966816fbfd5c1d920af3d38bef77"
BRIEFS = [f"P{i:03d}" for i in range(1, 31)]
PLAN_ARMS = ["A", "B", "C", "D", "C2", "A2", "A3", "A4"]  # A2-A4 are the variance block: arm A's samples 2 to 4
WITH_PLAN = {"A": 13, "B": 0, "C": 28, "D": 23, "C2": 26, "A2+A3+A4": 44}  # known before the scoring (report T2)
REPORT = ROOT / "docs/lab/paper/v2/rp031-report-v2.md"
HASH_LIST = "XC13-FILES.sha256"


class Stop(Exception):
    """The data are not complete or not as recorded. No score has been printed."""


# ---- 1. Where the files are. ADAPT HERE if the folder names differ. ----

# A score is <step>-<time>/<group>/stdout/<song>.txt. A song is P0nn_s<plan>-e<engine seed>; arm R and the route's final songs are P0nn.
# Group varA holds arm A's samples 2 to 4 (s2-s4). In arm D, s is the number of the plan ranked first. Groups R2-R6 are the supplement.
GROUPS = {"A", "B", "C", "C2", "D", "R", "varA", "C-route"}
SONG = re.compile(r"(?P<brief>P0\d\d)(_s(?P<plan>\d+)-e(?P<seed>[1-5]))?")
SCORE_FILE = re.compile(r"[^/]+/(?P<group>[^/]+)/stdout/(?P<song>[^/]+)\.txt")


def read_selection(folder, paths):
    """{brief: number of arm D's plan ranked first}, from the stored `lab rank` outputs. Ties go to the lowest number."""
    chosen = {}
    for path in paths:
        if hit := re.fullmatch(r"rank-d-[^/]+/stdout/(P0\d\d)\.txt", path):
            ranking = json.loads((folder / path).read_text(encoding="utf-8"))["result"]["ranking"]
            order = sorted((row["rank"], int(re.match(r"seed-(\d+)-", row["id"])[1]), row["score"]) for row in ranking["order"])
            tied = [number for _, number, score in order if score == order[0][2]]
            if ranking["ranker"] != "composite" or order[0][0] != 0 or order[0][1] != min(tied):
                raise Stop(f"{path}: not a composite ranking, or a tie that did not go to the lowest seed")
            chosen[hit[1]] = order[0][1]
    return chosen


def song_key(group, song, chosen):
    """(arm, brief, engine seed), or None for a group outside RP-031's tables and for arm D's plans that were not ranked first."""
    if group not in GROUPS:
        return None
    hit = SONG.fullmatch(song)
    if not hit or (group in ("R", "C-route")) != (hit["plan"] is None):
        raise Stop(f"unexpected song name: {group}/{song}")
    if group == "D" and int(hit["plan"]) != chosen.get(hit["brief"]):
        return None
    arm = "A" + hit["plan"] if group == "varA" else "C" if group == "C-route" else group
    return arm, hit["brief"], int(hit["seed"] or 1)


def locate(paths, chosen):
    """{kind: {(arm, brief, seed): path}} from the paths of the hash list. A file without a seed in its name is seed 1."""
    folders = {"e63": "score-e63-", "e57": "score-e57-", "route": "score-route-e63-"}
    found = {kind: {} for kind in folders}
    found["confidence"] = [p for p in paths if p.startswith("key-confidence-") and p.endswith("/key-confidence.csv")]
    found["validate"] = {}
    for path in paths:
        hit = SCORE_FILE.fullmatch(path)
        for kind, start in folders.items():
            if hit and path.startswith(start):
                key = song_key(hit["group"], hit["song"], chosen)
                if key is None:
                    continue
                if key in found[kind]:
                    raise Stop(f"two files for {kind} {key}")
                found[kind][key] = path
        if hit := re.fullmatch(r"realise-[^/]+/([^/]+)/stdout/(P0\d\d_s\d+)-validate\.txt", path):
            if key := song_key(hit[1], hit[2] + "-e1", chosen):
                found["validate"][key[:2]] = path
    return found


# ---- 2. Checks made before any score is read ----

def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def check_hashes(folder):
    """Every listed file is there and unchanged, and no score folder holds another file. Returns the listed paths.
    Loose files at the top (the operator's scripts and console logs) are never read as scores; they are only named."""
    listed = {}
    for line in (folder / HASH_LIST).read_text(encoding="utf-8").splitlines():
        if line.strip():
            digest, path = line.split(None, 1)
            listed[path.lstrip("*").replace("\\", "/").removeprefix("./")] = digest.lower()
    if not listed or any("holdout" in p.lower() for p in listed):
        raise Stop("the hash list is empty or names a sealed path")
    present = set()
    for top, dirs, names in os.walk(folder):
        dirs[:] = [d for d in dirs if "holdout" not in d.lower()]
        present |= {(Path(top) / n).relative_to(folder).as_posix() for n in names}
    bad = [f"missing: {p}" for p in sorted(set(listed) - present)]
    extra = sorted(present - set(listed) - {HASH_LIST})
    bad += [f"not in the hash list: {p}" for p in extra if "/" in p]
    bad += [f"differs: {p}" for p in sorted(set(listed) & present) if sha256(folder / p) != listed[p]]
    if bad:
        raise Stop("\n".join(bad))
    if extra:
        print(f"{len(extra)} loose files at the top are not in the hash list and are not read: {', '.join(extra)}")
    return sorted(listed)


def read_cells(path):
    with open(path, newline="", encoding="utf-8") as f:
        cells = {(r["arm"], r["brief"]): r["status"] for r in csv.DictReader(f)}
    if set(cells) != {(a, b) for a in PLAN_ARMS for b in BRIEFS}:
        raise Stop("the cell file does not hold 30 briefs for each arm")
    for arms, expected in WITH_PLAN.items():
        if sum(cells[a, b] == "ok" for a in arms.split("+") for b in BRIEFS) != expected:
            raise Stop(f"cells with a plan for {arms}: not the recorded {expected}")
    return cells


def expected_songs(cells):
    """Every song that should have been scored: five seeds for each plan, and arm R at seed 1 only (rulings 182)."""
    songs = {(a, b, s) for (a, b), status in cells.items() if status == "ok" for s in range(1, 6)}
    return songs | {("R", b, 1) for b in BRIEFS}


def check_complete(found, cells, not_realised):
    songs = expected_songs(cells)
    if not not_realised <= songs:
        raise Stop(f"not-realised songs that were never expected: {sorted(not_realised - songs)}")
    finals = {("C", b, 1) for b in BRIEFS if cells["C", b] == "ok"}
    for kind, want in (("e63", songs - not_realised), ("e57", songs - not_realised), ("route", finals)):
        have = set(found[kind])
        if have != want:
            raise Stop(f"{kind}: {len(want - have)} scores missing {sorted(want - have)[:8]}, "
                       f"{len(have - want)} not expected {sorted(have - want)[:8]}")
    if not found["confidence"]:
        raise Stop("no key-confidence.csv")


# ---- 3. Values ----

def read_score(path, brief, rule, stated):
    """The verdicts of one song, as {attribute: met}, after checking brief, rule and the stored share."""
    r = json.loads(Path(path).read_text(encoding="utf-8"))["result"]
    met = {x["name"]: x["met"] for x in r["attributes"] if x["met"] is not None}
    if r["prompt_id"] != brief or r["rule"] != rule or not met or abs(r["share"] - sum(met.values()) / len(met)) > 1e-12:
        raise Stop(f"{path}: wrong brief, wrong rule or inconsistent share")
    if rule == "e63" and set(met) != stated[brief]:
        raise Stop(f"{path}: the scored attributes are not those the brief states")
    return met


def share(met):
    return Fraction(sum(met.values()), len(met))


def cell_values(songs, arms, seeds):
    """{arm: {brief: mean share}}. A cell with fewer songs than seeds is a failed cell and gets None."""
    out = {}
    for arm in arms:
        out[arm] = {}
        for b in BRIEFS:
            got = [share(songs[arm, b, s]) for s in seeds if (arm, b, s) in songs]
            out[arm][b] = sum(got) / len(got) if len(got) == len(seeds) else None
    return out


def read_confidence(folder, files, chosen):
    """{(arm, brief, seed): confidence} of the plans' songs. Columns: group, song, realised_key_confidence."""
    out = {}
    for path in files:
        with open(folder / path, newline="", encoding="utf-8") as f:
            for r in csv.DictReader(f):
                key = None if r["group"] == "C-route" else song_key(r["group"], r["song"], chosen)
                if key is None:
                    continue
                value = float(r["realised_key_confidence"])
                if out.setdefault(key, value) != value:
                    raise Stop(f"two different key confidences for {key}")
    return out


def key_not_met(songs, confidence):
    """Table T3b: where the key confidence is 0, the verdicts that rest on the key (tonic and mode) become not met."""
    return {k: {n: v and not (n in ("key_tonic", "mode") and confidence[k] == 0) for n, v in met.items()}
            for k, met in songs.items()}


# ---- 4. Statistics: our own exact values, then the frozen program ----

def own_wilcoxon(diffs):
    """One-sided exact signed-rank test ("greater"), zeros dropped, tied sizes share the mean rank. Whole numbers only."""
    d = [x for x in diffs if x != 0]
    if not d:
        return {"zeros": len(diffs), "w_plus": 0, "p": Fraction(1)}
    sizes = sorted(abs(x) for x in d)
    doubled = [2 * sizes.index(abs(x)) + 1 + sizes.count(abs(x)) for x in d]  # twice the mean rank
    ways = {0: 1}  # rank sum -> number of sign patterns that give it
    for r in doubled:
        following = dict(ways)
        for total, count in ways.items():
            following[total + r] = following.get(total + r, 0) + count
        ways = following
    w = sum(r for r, x in zip(doubled, d) if x > 0)
    return {"zeros": len(diffs) - len(d), "w_plus": w / 2,
            "p": Fraction(sum(n for total, n in ways.items() if total >= w), 2 ** len(d))}


def own_shift(diffs):
    """Hodges-Lehmann: the median of the means of all pairs, each value also paired with itself."""
    return median((x + y) / 2 for x, y in combinations_with_replacement(diffs, 2))


def own_holm(ps):
    out, running = [None] * len(ps), 0
    for step, i in enumerate(sorted(range(len(ps)), key=lambda i: ps[i])):
        running = max(running, min(1, (len(ps) - step) * ps[i]))
        out[i] = running
    return out


class Studio:
    """Runs the frozen `studio stats` commands. run-log.jsonl keeps the program's hash, each command and its files' hashes."""

    def __init__(self, folder):
        self.folder = folder
        if sha256(PROGRAM) != PROGRAM_SHA256:
            raise Stop("the studio program is not the frozen one")
        folder.mkdir(parents=True)

    def call(self, name, command, params=None, data=None):
        argv, files = [PROGRAM, "studio", "stats", command], []
        if params is not None:
            file = self.folder / f"{name}.params.json"
            file.write_text(json.dumps(params) + "\n", encoding="utf-8", newline="\n")
            argv += ["--params", json.dumps(params)]
            files = [file] + ([data] if data else [])
        argv.append("--json")
        done = subprocess.run(argv, capture_output=True, timeout=60, cwd=self.folder,
                              env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
        (self.folder / f"{name}.json").write_bytes(done.stdout)
        with open(self.folder / "run-log.jsonl", "a", encoding="utf-8", newline="\n") as log:
            log.write(json.dumps({"program_sha256": PROGRAM_SHA256, "argv": argv, "rc": done.returncode,
                                  "input_sha256": {f.name: sha256(f) for f in files},
                                  "output_sha256": hashlib.sha256(done.stdout).hexdigest()}) + "\n")
        if done.returncode != 0:
            raise Stop(f"studio stats {command} ({name}) ended with {done.returncode}: {done.stderr[:300]!r}")
        return json.loads(done.stdout)["result"]


def near(a, b):
    a, b = float(a), float(b)
    return abs(a - b) <= 1e-9 * max(abs(a), abs(b)) or abs(a - b) < 1e-15


def compare(studio, name, file):
    """One registered comparison. The frozen program's values are returned; a disagreement with our own stops the run."""
    diffs = json.loads(file.read_text(encoding="utf-8"))["diffs"]
    if not diffs:
        return None
    params = {"data": file.resolve().as_posix(), "test": "wilcoxon", "alternative": "greater", "hl": True,
              "mde_power": 0.80, "alpha": 0.05}
    r = studio.call(f"paired-{name}", "paired", params, file)
    own, interval = own_wilcoxon(diffs), stats.hodges_lehmann(diffs)["interval"]
    pairs = [("p", r["p"], own["p"]), ("zeros", r["zeros"], own["zeros"]), ("W+", r["test_result"]["w_plus"], own["w_plus"]),
             ("shift", r["hl"]["estimate"], own_shift(diffs)), ("low", r["hl"]["interval"][0], interval[0]),
             ("high", r["hl"]["interval"][1], interval[1])]
    (studio.folder / f"check-{name}.txt").write_text(
        "".join(f"{what}: frozen {f!r}, own {float(o)!r}\n" for what, f, o in pairs), encoding="utf-8")
    if wrong := [what for what, f, o in pairs if not near(f, o)]:
        raise Stop(f"{name}: the frozen program and our own calculation differ in {wrong}; see check-{name}.txt")
    return r


# ---- 5. Tables: the report's own rows, with the waiting cells filled ----

def show(x, digits=3):
    """Round half away from zero (fill rule X-1)."""
    exact = Decimal(x.numerator) / Decimal(x.denominator) if isinstance(x, Fraction) else Decimal(str(round(float(x), 12)))
    s = str(exact.quantize(Decimal(1).scaleb(-digits), ROUND_HALF_UP))
    return s[1:] if s.startswith("-") and not s.strip("-0.") else s


def show_p(p):
    return "< 0.0001" if p < 0.0001 else show(p, 4)


def span(values):
    return f"{show(min(values))} to {show(max(values))}"


def summary(by_brief):
    """ITT n, median, range (a failed cell counts 0), then PP n, median, range (failed cells left out)."""
    itt, pp = [v or Fraction(0) for v in by_brief.values()], [v for v in by_brief.values() if v is not None]
    none = "not estimable (0 cells)"
    return [str(len(itt)), show(median(itt)), span(itt), str(len(pp)), show(median(pp)) if pp else none, span(pp) if pp else none]


class Table:
    """One table of the report. `fill` sets the cells that wait; a cell that was already final must not change."""

    def __init__(self, report, heading, number=0):
        part = report.split(f"\n### {heading}. ", 1)[1].split("\n#", 1)[0]
        blocks = [b for b in re.split(r"\n\s*\n", part) if b.lstrip().startswith("|")]
        rows = [[c.strip() for c in line.strip().strip("|").split("|")] for line in blocks[number].strip().splitlines()]
        self.title, self.head, self.rows = f"{heading}. {part.splitlines()[0]}", rows[0], rows[2:]

    def fill(self, row, values):
        for column, new in values.items():
            i = self.head.index(column)
            if "pending" not in row[i] and row[i] != new:
                raise Stop(f"{self.title}: {row[0]}, {column}: the report says {row[i]!r}, the data give {new!r}")
            row[i] = new

    def text(self):
        if any("pending" in c for r in self.rows for c in r):
            raise Stop(f"{self.title}: a cell is still waiting")
        rows = [self.head, ["---"] * len(self.head)] + self.rows
        return f"### {self.title}\n\n" + "\n".join("| " + " | ".join(r) + " |" for r in rows) + "\n"


def cost_and_validity(report, folder, cells, found, values):
    t1 = Table(report, "T1")
    offline = "n/a (offline arm, sends no request)"
    t1.fill(t1.rows[-1], {"cells": "30", "range": "n/a (design: 0 USD)", **{c: offline for c in t1.head[4:]}})

    def parses(plan):
        doc = json.loads((folder / found["validate"][plan]).read_text(encoding="utf-8"))["result"]
        return not any(d["severity"] == "error" for d in doc["diagnostics"])

    t2 = Table(report, "T2")
    groups = {"A": ["A"], "B": ["B"], "C": ["C"], "D (selected plan)": ["D"], "C2": ["C2"], "var-A": ["A2", "A3", "A4"]}
    for row in t2.rows[:-1]:
        arms = groups[row[0]]
        plans = [(a, b) for a in arms for b in BRIEFS if cells[a, b] == "ok"]
        whole = sum(values[a][b] is not None for a, b in plans)
        some = sum(any((a, b, s) in found["e63"] for s in range(1, 6)) for a, b in plans)
        known = all(p in found["validate"] for p in plans)
        t2.fill(row, {"parses": str(sum(map(parses, plans))) if known else "not read (no validate.json for every plan)",
                      "compiles": str(some), "realises (all 5 seeds)": str(whole), "failed (model outcome)": str(30 * len(arms) - whole)})
    songs = sum(v is not None for v in values["R"].values())
    t2.fill(t2.rows[-1], {"cells": "30", "parses": "n/a (no plan)", "compiles": "n/a (no plan)", "uncertain": "0", "not started": "0",
                          "realises (all 5 seeds)": f"{songs} (seed 1 only)", "failed (model outcome)": "n/a (no model)",
                          "top failure codes": "none"})
    return [t1, t2]


def adherence(report, found, values, recount, e57, route, confidence):
    t3 = Table(report, "T3")
    for row in t3.rows:
        t3.fill(row, dict(zip(t3.head[1:], summary(values[row[0][0]]))))
    final = Table(report, "T3", 1)
    final.fill(final.rows[0], dict(zip(final.head[1:], summary(route))))

    t3c = Table(report, "T3")
    t3c.title = ("T3c. E57 rule: adds the tempo hint and scores the key as one attribute; no test (rulings 182) "
                 "(exploratory, owner 2026-12-09; not confirmatory evidence)")
    t3c.rows = [[row[0], *summary(e57[row[0][0]])] for row in t3c.rows]

    t3b = Table(report, "T3b")
    for row in t3b.rows:
        arm = row[0][0]
        flat = [sum(confidence[k] == 0 for k in found["e63"] if k[:2] == (arm, b)) for b in BRIEFS]
        count = f"{sum(n > 0 for n in flat)} ({sum(flat)} songs)"
        _, itt_median, itt_range, _, pp_median, pp_range = summary(recount[arm])
        t3b.fill(row, dict(zip(t3b.head[1:], [count if any(flat) else "0", itt_median, itt_range, pp_median, pp_range])))
    return [t3, final, t3c, t3b]


def comparisons(report, frozen, holm):
    t = Table(report, "T4")
    for row in t.rows:
        arm, rows = row[0][-1], "itt" if row[1] == "ITT" else "pp"
        r = frozen[arm, rows]
        if r is None:
            t.fill(row, {"n pairs": "0", **{c: "not estimable (0 pairs)" for c in t.head[3:] if c != "Holm-adjusted p"}})
            continue
        none = "not estimable (no non-zero difference)"
        t.fill(row, {"n pairs": str(r["pairs"]), "zero differences": str(r["zeros"]), "HL shift": show(r["hl"]["estimate"]),
                     "HL 95% bootstrap interval": " to ".join(show(v) for v in r["hl"]["interval"]),
                     "W statistic": f"{r['test_result']['w_plus']:g}" if r["estimable"] else none,
                     "raw p (one-sided)": show_p(r["p"]) if r["estimable"] else none,
                     "achieved MDE (d)": show(r["mde"]["value"], 2) if r["mde"]["reached"] else "above 5 (search bound)"})
        if rows == "itt":
            t.fill(row, {"Holm-adjusted p": show_p(holm[arm]["adjusted_p"])})
    return [t]


def repeats(report, cells, found, values):
    t5 = Table(report, "T5")
    change = [(values["C2"][b] or 0) - (values["C"][b] or 0) for b in BRIEFS]
    differ = sum((values["C2"][b] is None) != (values["C"][b] is None) for b in BRIEFS)
    for row, new in zip(t5.rows[1:], (show(median(change)), span(change), str(differ))):
        t5.fill(row, {"value": new})

    t6 = Table(report, "T6")
    samples = ("A", "A2", "A3", "A4")
    itt = [[float(values[a][b] or 0) for a in samples] for b in BRIEFS]
    mixed = sum(0 < sum(values[a][b] is None for a in samples) < 4 for b in BRIEFS)
    sd = show(median(map(stdev, itt)))
    for row, new in zip(t6.rows[1:], (show(median(max(v) - min(v) for v in itt)),
                                      f"{sd} (divisor n - 1)", str(mixed))):
        t6.fill(row, {"value": new})

    t7 = Table(report, "T7")
    for row in t7.rows:
        cell = {a: "0" if values[a][row[0]] is None else show(values[a][row[0]]) for a in values}
        t7.fill(row, {a: cell[a] for a in ("A", "B", "C", "D", "R", "C2")})
        t7.fill(row, {"var-A (4 samples)": ", ".join(cell[a] for a in samples)})
        for a in PLAN_ARMS:
            got = [f"s{s}" for s in range(1, 6) if (a, row[0], s) in found["e63"]]
            if cells[a, row[0]] == "ok" and len(got) < 5:
                row[-1] += f"; {a}: realised seeds {len(got)} of 5: {' '.join(got) or 'none'}"
    return [t5, t6, t7]


# ---- 6. The whole run ----

def run(folder, out, not_realised=frozenset()):
    folder, out, cells_file = Path(folder), Path(out), HERE / "xc13-cells.csv"
    if out.exists():
        raise Stop(f"{out} exists already")
    paths = check_hashes(folder)
    chosen = read_selection(folder, paths)
    found = locate(paths, chosen)
    cells = read_cells(cells_file)
    if set(chosen) != {b for b in BRIEFS if cells["D", b] == "ok"}:
        raise Stop("the rankings do not cover exactly the briefs where arm D has a plan")
    check_complete(found, cells, set(not_realised))
    print("arm D, plan ranked first:", " ".join(f"{b}:{n}" for b, n in sorted(chosen.items())))
    print("hash list and completeness: ok;", sum(len(found[k]) for k in ("e63", "e57", "route")), "scores")

    prompts = json.loads((ROOT / "scripts/experiments/prompt_attributes.json").read_text(encoding="utf-8"))["prompts"]
    stated = {p["id"]: {k for k in ("key_tonic", "mode", "tempo", "metre") if p.get(k) and p[k]["source"] == "text"} for p in prompts}
    songs = {kind: {k: read_score(folder / p, k[1], "e57" if kind == "e57" else "e63", stated) for k, p in found[kind].items()}
             for kind in ("e63", "e57", "route")}
    per_cell = lambda s: {**cell_values(s, PLAN_ARMS, range(1, 6)), **cell_values(s, ["R"], [1])}
    values, e57, route = per_cell(songs["e63"]), per_cell(songs["e57"]), cell_values(songs["route"], ["C"], [1])["C"]
    confidence, five_arms = read_confidence(folder, found["confidence"], chosen), {k: v for k, v in songs["e63"].items() if k[0] in "ABCDR"}
    if lost := sorted(k for k in five_arms if k not in confidence):
        raise Stop(f"no key confidence for {len(lost)} songs, first {lost[:5]}")
    recount = per_cell(key_not_met(five_arms, confidence))

    out.mkdir(parents=True)
    number = lambda x: "" if x is None else float(x)
    with open(out / "values.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["brief", "arm", "plan", "e63_exact", "e63_pp", "e63_itt", "e63_pp_key_not_met", "e57_pp"])
        for b in BRIEFS:
            for a in values:
                v, again = values[a][b], number(recount[a][b]) if a in "ABCDR" else "not computed"
                w.writerow([b, a, cells.get((a, b), "none needed"), v if v is not None else "", number(v), float(v or 0), again, number(e57[a][b])])

    # The differences files come from the pinned ta_paid.py, so that the reproduction (step P-9a) can repeat them.
    for (arm, b, s), path in found["e63"].items():
        if arm in "ABCD":
            (out / "attributes" / arm / b).mkdir(parents=True, exist_ok=True)
            shutil.copyfile(folder / path, out / "attributes" / arm / b / f"s{s}.json")
    shutil.copyfile(cells_file, out / "cells.csv")
    studio, frozen = Studio(out / "stats"), {}
    studio.call("describe", "describe")
    for x in "ABD":
        with open(out / f"diffs-C-{x}.log", "w", encoding="utf-8") as log, contextlib.redirect_stdout(log):
            ta_paid.diffs(out / "cells.csv", out / "attributes", x, str(out / f"diffs-C-{x}"))
        c, other = values["C"], values[x]
        ours = {"itt": [float((c[b] or 0) - (other[b] or 0)) for b in BRIEFS],
                "pp": [float(c[b] - other[b]) for b in BRIEFS if c[b] is not None and other[b] is not None]}
        for rows in ("itt", "pp"):
            file = out / f"diffs-C-{x}-{rows}.json"
            if json.loads(file.read_text(encoding="utf-8"))["diffs"] != ours[rows]:
                raise Stop(f"{file.name}: ta_paid.py and this script give different differences")
            frozen[x, rows] = compare(studio, f"C-{x}-{rows}", file)

    p = [frozen[x, "itt"]["p"] for x in "ABD"]  # the program gives 1.0 when no difference is non-zero
    rows = studio.call("holm", "adjust", {"correction": "holm", "p": p})["rows"]
    if len(rows) != 3 or not all(near(r["adjusted_p"], o) for r, o in zip(rows, own_holm(p))):
        raise Stop("Holm: the frozen program and our own calculation differ")
    holm = dict(zip("ABD", rows))
    # Step 10's optional interval: the files are written but not run, because fill rule R-5 says it is not reported.
    for arm in "ABCDR":
        params = {"method": "percentile", "statistic": "median", "units": [float(v or 0) for v in values[arm].values()]}
        (out / "stats" / f"optional-bootstrap-{arm}.params.json").write_text(json.dumps(params) + "\n", encoding="utf-8", newline="\n")

    cases = {}  # which sentence of xc13-fill-plan.md section 1 applies
    for x in "ABD":
        r = frozen[x, "itt"]
        cases[x] = ("not estimable" if not r["estimable"] else "C higher" if holm[x]["rejected"] else
                    "C lower" if r["hl"]["interval"][1] < 0 else "no difference shown")
    report = REPORT.read_text(encoding="utf-8")
    filled = (cost_and_validity(report, folder, cells, found, values) + adherence(report, found, values, recount, e57, route, confidence)
              + comparisons(report, frozen, holm) + repeats(report, cells, found, values))
    note = "Sentences (xc13-fill-plan.md section 1): " + "; ".join(f"C and {x}: {c}" for x, c in cases.items()) + "\n"
    (out / "tables.md").write_text("\n".join([t.text() for t in filled] + [note]), encoding="utf-8", newline="\n")
    print(f"written: {out}. The frozen program and our own calculation agree.")
    return values, frozen, holm, cases


def write_cells(midigenesis_out):
    """Which cell has a plan, from the stored route records (the same reading as tables T2 and T7). No score is read."""
    import xc13_tables as stored
    s1, s2 = Path(midigenesis_out) / "rp031/stage1", Path(midigenesis_out) / "rp031/stage2"
    ab = stored.bench(s1 / "02-ab", *(s2 / f"b{i}-ab" for i in range(2, 6)))
    d = stored.ten_plans(stored.bench(s1 / "03-d", *(s2 / f"b{i}-d" for i in range(2, 6))), range(1, 11))
    var = stored.bench(s2 / "var-a")
    arms = {"A": stored.by_brief(ab, stored.A, 1), "B": stored.by_brief(ab, stored.B, 1), "D": d,
            "C": {b: stored.aisong(s1 / f"04-c-{b}" if b <= "P006" else s2 / f"c-{b}") for b in BRIEFS},
            "C2": {b: stored.aisong(s2 / f"c2-{b}") for b in BRIEFS}, **{f"A{s}": stored.by_brief(var, stored.A, s) for s in (2, 3, 4)}}
    with open(HERE / "xc13-cells.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["brief", "arm", "status"])
        w.writerows([b, a, "ok" if arms[a][b]["ok"] else "failed"] for a in PLAN_ARMS for b in BRIEFS)
    read_cells(HERE / "xc13-cells.csv")


# ---- 7. Self-test on made-up data ----

def make_folder(folder, cells, skip):
    """Made-up scores on the real cell map. Arms A, C, C2, R and the variance block meet everything at every seed. Arm D
    meets everything at seeds 1 to 3 and nothing at 4 and 5. Arm C's songs for P006 have key confidence 0."""
    prompts = json.loads((ROOT / "scripts/experiments/prompt_attributes.json").read_text(encoding="utf-8"))["prompts"]
    brief = {p["id"]: p for p in prompts}

    def put(path, b, rule, met):
        text = lambda k: brief[b].get(k) and brief[b][k]["source"] == "text"
        e63 = [{"name": k, "met": met if text(k) else None} for k in ("key_tonic", "mode", "tempo", "metre")]
        e57 = [{"name": "tempo", "met": False}, {"name": "metre", "met": met if brief[b]["metre"] else None}, {"name": "key", "met": met}]
        rows = e63 if rule == "e63" else e57
        used = [r["met"] for r in rows if r["met"] is not None]
        result = {"prompt_id": b, "rule": rule, "attributes": rows, "share": sum(used) / len(used)}
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps({"ok": True, "result": result}), encoding="utf-8")

    confidence = []
    for arm, b, s in sorted(expected_songs(cells) - skip):
        met = arm != "D" or s <= 3
        group = "varA" if arm in ("A2", "A3", "A4") else arm
        plan = {"A2": 2, "A3": 3, "A4": 4, "D": 7}.get(arm, 1)  # in arm D the number of the plan ranked first, here always 7
        song = b if arm == "R" else f"{b}_s{plan}-e{s}"
        put(folder / "score-e63-TEST" / group / "stdout" / f"{song}.txt", b, "e63", met)
        put(folder / "score-e57-TEST" / group / "stdout" / f"{song}.txt", b, "e57", met)
        confidence.append([group, song, 0 if (arm, b) == ("C", "P006") else 0.8])
    for b in BRIEFS:
        if cells["C", b] == "ok":
            put(folder / f"score-route-e63-TEST/C-route/stdout/{b}.txt", b, "e63", True)
    for b in BRIEFS:
        if cells["D", b] == "ok":  # plan 7 is ranked first; plan 2 is ranked second
            rows = [{"rank": 0, "id": "seed-7-x", "score": 0.6}, {"rank": 1, "id": "seed-2-x", "score": 0.5}]
            path = folder / f"rank-d-TEST/stdout/{b}.txt"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(json.dumps({"result": {"ranking": {"ranker": "composite", "order": rows}}}), encoding="utf-8")
    for s in range(1, 6):  # arm D's second plan for P001 meets everything and has no key confidence 0: it must be left out
        put(folder / f"score-e63-TEST/D/stdout/P001_s2-e{s}.txt", "P001", "e63", True)
        put(folder / f"score-e57-TEST/D/stdout/P001_s2-e{s}.txt", "P001", "e57", True)
    put(folder / "score-e63-TEST/R4-Chigh/stdout/P001_s1-e1.txt", "P001", "e63", False)  # a supplement song, which must be left out
    confidence.append(["R4-Chigh", "P001_s1-e1", 0])
    for n in (0, 1):
        (folder / f"key-confidence-TEST{n}").mkdir(parents=True)
        with open(folder / f"key-confidence-TEST{n}/key-confidence.csv", "w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerows([["group", "song", "realised_key_confidence"], *confidence[n::2]])
    write_hash_list(folder)


def write_hash_list(folder):
    files = sorted(p for p in folder.rglob("*") if p.is_file() and p.name != HASH_LIST)
    (folder / HASH_LIST).write_text("".join(f"{sha256(p)}  {p.relative_to(folder).as_posix()}\n" for p in files), encoding="utf-8")


def must_refuse(folder, out, skip, word):
    """The run must stop, name the reason, print nothing and write nothing."""
    printed, reason = io.StringIO(), None
    try:
        with contextlib.redirect_stdout(printed):
            run(folder, out, skip)
    except Stop as e:
        reason = str(e)
    assert reason and word in reason and printed.getvalue() == "" and not out.exists(), (word, reason)
    print("refused as it should:", reason.splitlines()[0][:100])


def selftest():
    # (a) Small samples, worked by hand in xc13-fill-plan.md section 8.
    third = Fraction(1, 3)
    assert own_wilcoxon([Fraction(0), third, third, -third, 2 * third, 3 * third]) == {"zeros": 1, "w_plus": 13, "p": Fraction(4, 32)}
    assert own_wilcoxon([Fraction(0)] * 4) == {"zeros": 4, "w_plus": 0, "p": 1}
    assert own_shift([1, 2, 6]) == 2.75 and [round(x, 12) for x in own_holm([0.01, 0.04, 0.03])] == [0.03, 0.06, 0.06]
    assert (show(Fraction(1, 2000)), show(-0.0005), show(Fraction(-1, 9999))) == ("0.001", "-0.001", "0.000")

    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        folder, cells = tmp / "scores", read_cells(HERE / "xc13-cells.csv")
        skip = {("C", "P002", 4), ("C", "P002", 5)}  # arm C's plan for P002 gives a song at 3 of 5 seeds only
        make_folder(folder, cells, skip)
        must_refuse(folder, tmp / "no1", set(), "scores missing")  # nobody has confirmed the two missing songs
        values, frozen, holm, cases = run(folder, tmp / "out", skip)

        # (b) The comparisons, counted by hand from the cell map (fill plan section 8).
        assert values["C"]["P002"] is None and values["D"]["P001"] == Fraction(3, 5)
        assert all(v is None for v in values["B"].values())  # an arm that failed everywhere
        expected = {("A", "itt"): (10, 178.5, Fraction(1351, 2 ** 20), 0.5), ("B", "itt"): (3, 378, Fraction(1, 2 ** 27), 1.0),
                    ("D", "itt"): (1, 390, Fraction(8144, 2 ** 29), 0.4), ("D", "pp"): (0, 231, Fraction(1, 2 ** 21), 0.4)}
        for (arm, rows), (zeros, w, p, shift) in expected.items():
            r = frozen[arm, rows]
            print(f"C - {arm} {rows}: p frozen {r['p']!r}, by hand {float(p)!r}; W+ {r['test_result']['w_plus']}; zeros {r['zeros']}; "
                  f"shift {r['hl']['estimate']}")
            assert (r["zeros"], r["test_result"]["w_plus"]) == (zeros, w) and near(r["p"], p) and near(r["hl"]["estimate"], shift)
        assert frozen["A", "pp"]["zeros"] == 10 and not frozen["A", "pp"]["estimable"] and frozen["B", "pp"] is None
        for arm, by_hand in (("A", Fraction(1351, 2 ** 20)), ("B", Fraction(3, 2 ** 27)), ("D", Fraction(2 * 8144, 2 ** 29))):
            print(f"C - {arm} Holm: frozen {holm[arm]['adjusted_p']!r}, by hand {float(by_hand)!r}")
            assert near(holm[arm]["adjusted_p"], by_hand)
        assert set(cases.values()) == {"C higher"}

        # (c) The tables.
        text = (tmp / "out/tables.md").read_text(encoding="utf-8")
        for row in ("| A | 30 | 0.000 | 0.000 to 1.000 | 13 | 1.000 | 1.000 to 1.000 |",
                    "| B | 30 | 0.000 | 0.000 to 0.000 | 0 | not estimable (0 cells) | not estimable (0 cells) |",
                    "| C | 30 | 1.000 | 0.000 to 1.000 | 27 | 1.000 | 1.000 to 1.000 |",
                    "| D | 30 | 0.600 | 0.000 to 0.600 | 23 | 0.600 | 0.600 to 0.600 |",
                    "| C | 1 (5 songs) | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 |",
                    "| C2 - C adherence, range | -1.000 to 1.000 |", "| briefs where validity differs | 5 |",
                    "| per-brief adherence range, median over briefs | 1.000 |",
                    "| briefs where validity differs across the 4 samples | 23 |", "C: realised seeds 3 of 5: s1 s2 s3"):
            assert row in text, row

        # (d) The optional bootstrap file has the form the program accepts. (e) When every difference is 0, p is 1.
        studio = Studio(tmp / "more")
        params = json.loads((tmp / "out/stats/optional-bootstrap-D.params.json").read_text(encoding="utf-8"))
        assert studio.call("bootstrap", "bootstrap", params)["row"]["estimate"] == 0.6
        (tmp / "zero.json").write_text('{"diffs": [0.0, 0.0, 0.0]}', encoding="utf-8")
        r = compare(studio, "zero", tmp / "zero.json")
        assert r["p"] == 1.0 and not r["estimable"]

        # (f) A changed file, a missing file, and a missing file that was also taken off the hash list.
        victim = folder / "score-e63-TEST/D/stdout/P001_s7-e1.txt"
        victim.write_bytes(victim.read_bytes() + b" ")
        must_refuse(folder, tmp / "no2", skip, "differs: ")
        victim.unlink()
        must_refuse(folder, tmp / "no3", skip, "missing: ")
        write_hash_list(folder)
        must_refuse(folder, tmp / "no4", skip, "scores missing")
    print("self-test: pass")


def main(argv):
    try:
        if argv == ["--selftest"]:
            selftest()
        elif len(argv) == 2 and argv[0] == "cells":
            write_cells(argv[1])
        elif len(argv) in (3, 5) and argv[0] == "run" and argv[3:4] in ([], ["--not-realised"]):
            names = Path(argv[4]).read_text(encoding="utf-8").split() if len(argv) == 5 else []
            run(argv[1], argv[2], {(a, b, int(s.lstrip("s"))) for a, b, s in (n.split("/") for n in names)})
        else:
            print(__doc__)
            return 2
    except Stop as e:
        print(f"STOPPED:\n{e}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
