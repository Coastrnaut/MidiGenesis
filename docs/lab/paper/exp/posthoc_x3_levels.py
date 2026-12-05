"""POST HOC, EXPLORATORY (not preregistered): what the X3 levels actually sampled, and response magnitudes.

1. Effect sizes from the recorded X3 run (x3_results.json): per strategy, the change in notes per bar between the
   lowest and highest preregistered level, its relative change, and that range divided by the pooled within-level
   (between-seed) SD.
2. With --exe: a level map on the pinned binary, offline. `preview STRATEGY --param P=v --seed s --bars 8` for
   density v in {1, 1.6, 2, 2.2, 2.8, 2.99, 3, 3.4, 4} and energy v in {0, 0.1, ..., 1.0}, seeds 1-3. Outputs that are
   byte-identical are grouped, and notes per bar are reported for the integer density levels 1-4.
Level-map songs are also kept in out/experiments/paper-x3-levels/<run-utc>/songs/ (RP-185).
usage: python -I posthoc_x3_levels.py RUNDIR OUTDIR [--exe PATH]
"""
import json
import math
import os
import subprocess
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))  # docs/lab: keep_songs
from common import sha256  # noqa: E402
from stats import spearman  # noqa: E402
from x3_run import midi_notes  # noqa: E402
from keep_songs import Songs, command_of  # noqa: E402

DENSITY_VALUES = [1, 1.6, 2, 2.2, 2.8, 2.99, 3, 3.4, 4]
ENERGY_VALUES = [round(0.1 * i, 1) for i in range(11)]
SEEDS = [1, 2, 3]
BARS = 8


def effect_sizes(rows):
    out = []
    for r in rows:
        lv = r["notes_per_bar_by_level"]
        keys = sorted(lv, key=float)
        means = {k: sum(v) / len(v) for k, v in lv.items()}
        ss = sum((x - means[k]) ** 2 for k, v in lv.items() for x in v)
        dof = sum(len(v) - 1 for v in lv.values())
        sd = math.sqrt(ss / dof) if dof else float("nan")
        rng = means[keys[-1]] - means[keys[0]]
        out.append({"strategy": r["strategy"], "param": r["param"], "rho": r["rho_notes_per_bar"],
                    "mean_low": means[keys[0]], "mean_high": means[keys[-1]], "change": rng,
                    "relative_change": rng / means[keys[0]] if means[keys[0]] else None,
                    "pooled_within_level_sd": sd, "change_over_sd": rng / sd if sd else (float("inf") if rng else 0.0)})
    return out


def level_map(exe, out, rows):
    d = os.path.join(out, "x3_levels")
    os.makedirs(d, exist_ok=True)
    songs = Songs("paper-x3-levels")
    res = []
    for r in rows:
        values = DENSITY_VALUES if r["param"] == "density" else ENERGY_VALUES
        by_seed = defaultdict(dict)
        npb = defaultdict(list)
        for v in values:
            for s in SEEDS:
                f = os.path.join(d, f"{r['strategy']}_{r['param']}_{v:g}_s{s}.mid")
                cmd = [exe, "preview", r["strategy"], "--param", f"{r['param']}={v:g}", "--seed", str(s),
                       "--bars", str(BARS), "--out", f]
                pr = subprocess.run(cmd, capture_output=True, text=True)
                if pr.returncode != 0 or not os.path.exists(f):
                    by_seed[s][v] = None
                    continue
                songs.keep(f, r["param"], f"{r['strategy']}_{v:g}", s, command=command_of(cmd))
                by_seed[s][v] = sha256(f)
                npb[v].append(midi_notes(f)[0] / BARS)
        # group values whose output is identical for every seed
        groups, seen = [], set()
        for v in values:
            if v in seen:
                continue
            g = [w for w in values if all(by_seed[s].get(w) == by_seed[s].get(v) for s in SEEDS)]
            seen.update(g)
            groups.append(g)
        row = {"strategy": r["strategy"], "param": r["param"], "identical_output_groups": groups,
               "distinct_levels": len(groups),
               "mean_notes_per_bar": {f"{v:g}": sum(x) / len(x) for v, x in npb.items() if x}}
        if r["param"] == "density":
            ints = [1, 2, 3, 4]
            xs = [v for v in ints for _ in npb[v]]
            ys = [y for v in ints for y in npb[v]]
            row["rho_integer_levels_1_4"] = spearman(xs, ys)
        res.append(row)
    return res


def main() -> int:
    run, out = sys.argv[1], sys.argv[2]
    exe = os.path.abspath(sys.argv[sys.argv.index("--exe") + 1]) if "--exe" in sys.argv else None
    os.makedirs(out, exist_ok=True)
    rows = json.load(open(os.path.join(run, "x3_results.json"), encoding="utf-8"))["rows"]
    res = {"label": "post hoc, exploratory",
           "preregistered_level_to_value": {r["strategy"]: {str(l): r["min"] + l * (r["max"] - r["min"])
                                                            for l in (0.2, 0.4, 0.6, 0.8)} for r in rows},
           "effect_sizes": effect_sizes(rows)}
    if exe:
        res["level_map"] = level_map(exe, out, rows)
    json.dump(res, open(os.path.join(out, "posthoc_x3_levels.json"), "w"), indent=1)
    for e in res["effect_sizes"]:
        print(f"{e['strategy']:24s} {e['param']:8s} rho={e['rho']:.3f} {e['mean_low']:.3f}->{e['mean_high']:.3f} "
              f"rel={e['relative_change']:.3f} change/sd={e['change_over_sd']:.2f}")
    for m in res.get("level_map", []):
        print(m["strategy"], m["param"], m["distinct_levels"], m["identical_output_groups"],
              {k: round(v, 3) for k, v in m["mean_notes_per_bar"].items()}, m.get("rho_integer_levels_1_4"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
