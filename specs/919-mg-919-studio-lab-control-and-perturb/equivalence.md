# Equivalence log: `studio lab control` and `studio lab perturb` (MG-919)

Research equivalence-checklist section 1 (D/S/P inputs only), condition 9, Track C byte identity and the round plan's
pinned behaviour "E59: trivial controls are byte-identical SMF". The Python is unchanged in this branch; the scripts
below imported scripts/experiments/e59, e64 and e02 analysis.py once (2026-12-07, Python 3.12.10, `python -I`), and
their output is committed as tests/fixtures/r7/lab/expected/oracle.json. CTest never runs Python.

## Inputs by class

| class | inputs |
|---|---|
| D | tests/fixtures/r7/smf/{reference, mixed_meter, pickup_compound, five_minute, layered, short_intro}.mid (MG-917's real-studio realisations of development plans, manifest tests/fixtures/r7/smf/manifest.json) and, for the swap, their plans tests/fixtures/mgl/{compile/reference, harmony/mixed_meter, harmony/pickup_compound, arrangement/five_minute, register_planner/layered, robustness/short_intro}.mgl |
| S | tests/fixtures/r7/lab/s1_drums_only.mid (drums only, no metre event), s2_empty.mid (no notes), s3_six_eight.mid (ppq 96, 6/8, a tempo change, notes at tick 0, drums); written once by the scratch generator below with smf.write |
| P | none needed beyond S: the drum-only and empty songs are the not-applicable cases |

Seeds: controls use E59's SEEDS (20261203, 20261204, 20261205) plus 1 and 987654321; perturbations use 20261204,
20261210 (E64's SEED + song numbers 1 and 7, not tied to any registered song) and 42. No R6-004 song, recorded LLM output,
holdout or backup is read.

## Scripts (scratch, run once)

Synthetic songs:

```python
"""MG-919 synthetic songs (scratch generator, not committed; the bytes are committed as class S fixtures)."""
import sys
from pathlib import Path
root = Path(sys.argv[1]); sys.path.insert(0, str(root / "scripts/experiments"))
import smf
out = root / "tests/fixtures/r7/lab"
def song(ppq, tracks):
    return {"format": 1, "ppq": ppq, "tracks": tracks}
def notes(ch, items):
    ev = []
    for on, p, d, v in items:
        ev += [(on, "on", ch, p, v), (on + d, "off", ch, p)]
    return sorted(ev, key=lambda e: (e[0], 0 if e[1] == "off" else 1))
cond = {"name": "conductor", "events": [(0, "tempo", 600000), (0, "metre", 6, 8), (720, "tempo", 400000)]}
# s1: drum-only (channel index 9), 4/4 default (no metre event)
drums = {"name": "drums", "events": notes(9, [(t, 36 + (t // 240) % 3, 120, 100) for t in range(0, 3840, 240)])}
(out / "s1_drums_only.mid").write_bytes(smf.write(song(480, [drums])))
# s2: empty song (a tempo, no notes)
(out / "s2_empty.mid").write_bytes(smf.write(song(480, [{"name": "conductor", "events": [(0, "tempo", 500000)]}])))
# s3: 6/8 with a tempo change, ppq 96, two pitched tracks and drums, notes at tick 0 (jitter clamping)
lead = {"name": "lead", "events": notes(0, [(0, 72, 48, 90), (0, 76, 48, 80), (48, 79, 96, 85), (144, 74, 48, 70), (288, 81, 144, 95), (500, 77, 30, 60)])}
bass = {"name": "bass", "events": notes(1, [(0, 40, 144, 100), (144, 43, 144, 100), (288, 45, 288, 100)])}
perc = {"name": "perc", "events": notes(9, [(0, 42, 24, 80), (72, 42, 24, 80), (144, 38, 24, 90)])}
(out / "s3_six_eight.mid").write_bytes(smf.write(song(96, [cond, lead, bass, perc])))
print("ok")
```

Oracle:

```python
"""MG-919 oracle run (scratch, not committed): E59 controls, E64 perturbations, E02 swap and random.Random draws."""
import hashlib, importlib.util, json, random, sys, tempfile
from pathlib import Path
root = Path(sys.argv[1]); sys.path.insert(0, str(root / "scripts/experiments"))
import smf
def load(name, rel):
    spec = importlib.util.spec_from_file_location(name, root / rel)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
e59 = load("e59", "scripts/experiments/e59/analysis.py")
e64 = load("e64", "scripts/experiments/e64/analysis.py")
e02 = load("e02", "scripts/experiments/e02/analysis.py")
sh = lambda b: hashlib.sha256(b).hexdigest()
DEV = ["reference", "mixed_meter", "pickup_compound", "five_minute", "layered", "short_intro"]
PLAN = {"reference": "tests/fixtures/mgl/compile/reference.mgl", "mixed_meter": "tests/fixtures/mgl/harmony/mixed_meter.mgl",
        "pickup_compound": "tests/fixtures/mgl/harmony/pickup_compound.mgl", "five_minute": "tests/fixtures/mgl/arrangement/five_minute.mgl",
        "layered": "tests/fixtures/mgl/register_planner/layered.mgl", "short_intro": "tests/fixtures/mgl/robustness/short_intro.mgl"}
SONGS = [("D", f"tests/fixtures/r7/smf/{s}.mid") for s in DEV] + \
        [("S", f"tests/fixtures/r7/lab/{n}") for n in ("s1_drums_only.mid", "s2_empty.mid", "s3_six_eight.mid")]
CTRL = {"constant": "chord", "arpeggio": "arpeggio", "random": "random"}
PERT = {"displace": "displace", "transpose-top": "transpose", "jitter": "jitter"}
SEEDS = list(e59.SEEDS) + [1, 987654321]
PSEEDS = [e64.SEED + 1, e64.SEED + 7, 42]
out = {"songs": [], "control": [], "perturb": [], "swap": [], "draws": {}}
for cls, rel in SONGS:
    data = (root / rel).read_bytes()
    out["songs"].append({"class": cls, "file": rel, "sha256": sh(data)})
    shp = e59.shape(root / rel)
    for kind, gen in CTRL.items():
        for seed in SEEDS:
            with tempfile.TemporaryDirectory() as d:
                p = Path(d) / "c.mid"
                notes = e59.make_control(gen, shp, seed)
                e59.write_smf(p, shp["tempo_usec"], shp["metre"], notes)
                out["control"].append({"file": rel, "kind": kind, "seed": seed, "shape": shp, "notes": len(notes), "sha256": sh(p.read_bytes())})
    song = smf.read(data)
    for kind, k in PERT.items():
        for level in (1, 2, 3):
            strength = e64.KINDS[k]["strengths"][level - 1]
            for seed in PSEEDS:
                notes, n = e64.perturb(song, k, strength, random.Random(seed))
                row = {"file": rel, "kind": kind, "level": level, "strength": strength, "seed": seed, "moved": n}
                row["sha256"] = None if notes is None else sh(smf.write(e64.rebuild(song, notes)))
                out["perturb"].append(row)
for s in DEV:
    text = (root / PLAN[s]).read_text(encoding="utf-8")
    secs, start = e02.sections(e02.statements(text)), 0
    for x in secs:
        x["start"], start = start, start + x["bars"]
    pair = next(((x, y) for i, x in enumerate(secs) for y in secs[i + 1:] if x["bars"] == y["bars"] and x["type"] != y["type"]), None)
    mid = root / f"tests/fixtures/r7/smf/{s}.mid"
    row = {"plan": PLAN[s], "song": f"tests/fixtures/r7/smf/{s}.mid"}
    if pair is None:
        row.update(status="not_applicable", sha256=None)
    else:
        bar = e02.bar_ticks(smf.read(mid.read_bytes()))
        row.update(status="perturbed", sha256=sh(e02.swap_notes(mid.read_bytes(), *pair, bar)), bar_ticks=bar,
                   a=pair[0]["name"], b=pair[1]["name"])
    out["swap"].append(row)
for seed in (0, 1, 20261203, 2 ** 40 + 5):
    r = random.Random(seed)
    out["draws"][str(seed)] = {"bits32": [r.getrandbits(32) for _ in range(3)], "bits64": str(r.getrandbits(64)),
                               "below4": [r.randrange(4) for _ in range(5)], "below1000003": r.randrange(1000003),
                               "sample10_4": r.sample(range(10), 4), "sample1000_30": r.sample(range(1000), 30),
                               "randint": [r.randint(-5, 5) for _ in range(5)]}
print(json.dumps(out, indent=1, sort_keys=True))
```

## Verdicts

| check | cases | verdict |
|---|---|---|
| control shape (tempo, metre, quarters) | 9 songs | identical (core.r7_lab_control) |
| control SMF bytes and note count (E59 pinned behaviour) | 9 songs x 3 kinds x 5 seeds = 135 | identical sha256 (core.r7_lab_control; cli.r7_lab_control on the core host for all, ws host for the first song) |
| random.Random port: getrandbits(32/64), randrange(4), randrange(1000003), sample (pool and set branches), randint | 4 seeds | identical draws (core.r7_lab_perturb) |
| perturbation bytes and moved count | 9 songs x 3 kinds x 3 levels x 3 seeds = 243 (72 not applicable: drum-only, empty and note-free songs for displace and transpose-top) | identical (core.r7_lab_perturb; cli.r7_lab_control) |
| E02 section swap | 6 development plans: 2 with a pair (layered, short_intro: VERSE/CHORUS, 1920 ticks per bar) identical bytes; 4 without a pair not applicable | identical |

## Known differences

- Names: constant = E59 chord; transpose-top = E64 transpose; strengths by level 1..3; status perturbed /
  not_applicable (E64 returned (None, 0)).
- A metre with numerator 0 or a denominator above 1920 is refused (exit 5) where E59 divided by zero.
- PyRandom is a private copy in src/analysis/lab_perturb.cpp until the shared port of MG-898 lands; the draw test pins
  the outputs that port must keep.

## Condition 9

tests/fixtures/r7/lab/real/outputs.json holds 9 results of the real studio (three controls, three perturbations, a
not-applicable perturbation, a swap and a not-applicable swap); cli.r7_lab_control regenerates them (R1) and fails when a
key MG-934, MG-938 or MG-930 reads (control: sha256, out, notes, shape; perturb: status, sha256, out, moved, pair) is
missing (K1).

## Path-map row proposals

| old path | new command | tests |
|---|---|---|
| scripts/experiments/e59/analysis.py shape, triad, make_control (+ write_smf through MG-917) | `studio lab control --kind constant|arpeggio|random --like SONG --seed S` | core.r7_lab_control, cli.r7_lab_control |
| scripts/experiments/e64/analysis.py perturb, KINDS strengths, random.Random(SEED + number), rebuild + smf.write | `studio lab perturb --kind displace|transpose-top|jitter --strength 1..3 --seed S` | core.r7_lab_perturb, cli.r7_lab_control |
| scripts/experiments/e02/analysis.py swap_notes, bar_ticks, red_team_swap's pair rule | `studio lab perturb --kind swap --plan PLAN` | core.r7_lab_perturb, cli.r7_lab_control |

## Re-realisation after MG-894 (2026-12-07)

Merging main brought MG-894 (section ENERGY scales velocity by (0.6+0.4e)/0.8), so reference, five_minute and layered
and their re-imports realise to new bytes (mixed_meter, pickup_compound and short_intro are unchanged). The fixtures were
realised again with their recorded commands, and the oracle scripts above were re-run against the unchanged Python on
the new fixtures. The lab real outputs were recaptured as well. The realisation-derived fixtures are behaviour pins with
their property tests, so a later product change regenerates them in the same way.
