"""E03 X3b compiled-song parameter adherence (MG-784, R6-054): registered analysis, run by run_experiment.py.

For each settable parameter (density, energy, swing, velocity, TENSION), each of the 24 R6-004 songs, 11 grid levels
(fractional values included) and 3 seeds of the 20261203 family, the song's MGL plan is edited to set that parameter
alone, realised offline with `studio export --format mid --seed S`, and the parameter's measured counterpart is read
from the MIDI file. Unit = song: Spearman rho between set and measured value over its 33 points. Primary: per parameter
a one-sided exact Wilcoxon signed-rank test of (rho - 0.9) over the songs; the entry's one raw p is the largest of the
five (intersection-union); Holm runs once in R6-090. Secondaries: permutation test of rho = 0, dead zones (adjacent
levels with byte-identical output), RT-C16-2, and the TENSION x ENERGY interaction coefficient (3 x 3 arm).

Outcome (spec FR-004): not_estimable when a cell is not observed, with a coverage table; contrary when a parameter's
median rho is below 0; support when p < 0.05, every median rho > 0.9 and no dead zone; null otherwise.
The plan edits and measures (specs/784-*/contracts/e03-analysis.md) are an adapter checked on the frozen build.
"""
import hashlib
import json
import math
import re
import shutil
import tempfile
from functools import lru_cache
from pathlib import Path

import smf
import stats

# C13 (amendment (h), docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md): no mg.multiverse.raw/1
# table; the runner lists this reason in the manifest's raw_tables and E39 lists the primary as not covered.
RAW_TABLE_NOT_REPRESENTABLE = (
    "intersection-union primary over five parameters (the smallest per-parameter median of a per-song "
    "Spearman rho computed across all seeds and levels); the estimate is a level, not a signed paired "
    "difference, and no single reference reproduces it"
)

SONGS = [f"main-{n:02d}" for n in range(1, 25)]
SEEDS = [20261203, 20261204, 20261205]  # the first 3 run seeds of the fixture manifest
SONG_DIR = "tests/fixtures/r6/main/songs"
GRID = [i / 10 for i in range(11)]
PARAMS = {"density": GRID, "energy": GRID, "swing": GRID, "velocity": [0.25 + 0.125 * i for i in range(11)],
          "tension": GRID}
CROSS = (0.0, 0.5, 1.0)  # TENSION x ENERGY interaction arm
THRESHOLD, ALPHA, DEAD_ZONE_UPHELD = 0.9, 0.05, 0.25
SWING_PROBE = "TRACK E03_SWING { ENGINE groove_swing_riff; ROLE LEAD; PARAM swing = %s }"
DRUM_PROBE = "TRACK E03_DRUMS { ENGINE drums_rock; ROLE DRUMS; PARAM velocity = %s }"
DRUM_CHANNEL = 9


# ------------------------------------------------------------------------------------------------- plan edits
def num(v):
    return f"{v:g}"


def set_section_item(line, item, v):
    """SECTION line with `item v` (an existing item, ramp included, is replaced)."""
    if "{" not in line:
        return f"{line} {{ {item} {num(v)} }}"
    head, body = line.split("{", 1)
    items = [x.strip() for x in body.rsplit("}", 1)[0].split(";") if x.strip()]
    items = [x for x in items if not x.startswith(item + " ")] + [f"{item} {num(v)}"]
    return f"{head}{{ {'; '.join(items)} }}"


def first_item(line, item):
    """TRACK line with `item` as its first top-level item."""
    return re.sub(r"^(TRACK \S+ \{)\s*", lambda m: f"{m.group(1)} {item}; ", line, count=1)


def edit_plan(text, param, v, energy=None):
    """The plan with one parameter set to v on every carrier (energy: the interaction arm's second factor)."""
    lines, out, drums = text.splitlines(), [], False
    for ln in lines:
        if ln.startswith("SECTION"):
            if param in ("energy", "tension"):
                ln = set_section_item(ln, param.upper(), v)
            if energy is not None:
                ln = set_section_item(ln, "ENERGY", energy)
        elif ln.startswith("TRACK") and param == "density" and "ENGINE " in ln:
            ln = re.sub(r"DENSITY [0-9.]+", f"DENSITY {num(v)}", ln)
            if "DENSITY" not in ln.split(" IN ", 1)[0]:
                ln = first_item(ln, f"DENSITY {num(v)}")
        elif ln.startswith("TRACK") and param == "velocity" and "ENGINE drums_" in ln:
            drums = True
            ln = first_item(re.sub(r"PARAM velocity = [0-9.]+;?\s*", "", ln), f"PARAM velocity = {num(v)}")
        out.append(ln)
    if param == "swing":
        out.append(SWING_PROBE % num(v))
    if param == "velocity" and not drums:
        out.append(DRUM_PROBE % num(v))
    return "\n".join(out) + "\n", (param == "swing" or (param == "velocity" and not drums))


# ----------------------------------------------------------------------------------------------------- measures
def measure(param, data):
    """The measured counterpart of one realisation (MIDI bytes); TENSION gives per-track components; None if absent."""
    song = smf.read(data)
    notes = smf.notes(song)
    if param == "density":
        return len(notes)
    if param == "energy":
        return stats.mean([n[4] for n in notes]) if notes else None
    if param == "velocity":
        v = [n[4] for n in notes if n[5] == DRUM_CHANNEL]
        return stats.mean(v) if v else None
    if param == "swing":
        idx = [i for i, t in enumerate(song["tracks"]) if t["name"] == "E03_SWING"]
        ppq = song["ppq"]
        off = [(n[1] % ppq) / ppq for n in notes if idx and n[0] == idx[0] and n[1] % ppq]
        return stats.mean(off) if off else None
    comps = {}  # tension: per pitched track (distinct onsets, mean pitch, mean velocity)
    for t in sorted({n[0] for n in notes if n[5] != DRUM_CHANNEL}):
        mine = [n for n in notes if n[0] == t]
        comps[str(t)] = (len({n[1] for n in mine}), stats.mean([n[2] for n in mine]), stats.mean([n[4] for n in mine]))
    return comps or None


def tension_index(points):
    """MG-673 FR-003 index over grid points: per track D, V / track mean and R - track mean, mean over tracks, then
    the mean of the three components' average ranks."""
    tracks = [t for t in points[0] if all(t in p for p in points)]
    comp = []
    for k in range(3):
        per = []
        for t in tracks:
            vals = [p[t][k] for p in points]
            m = stats.mean(vals)
            per.append([x - m for x in vals] if k == 1 else [x / m if m else 0.0 for x in vals])
        comp.append(stats._ranks([stats.mean([row[i] for row in per]) for i in range(len(points))]) if per
                    else [0.0] * len(points))
    return [stats.mean([comp[k][i] for k in range(3)]) for i in range(len(points))]


# ---------------------------------------------------------------------------------------------------- realising
def discover(catalog):
    for cmd in (catalog or {}).get("result", {}).get("commands", []):
        if cmd.get("id") == "export":
            return cmd
    return None


def realise(ctx, tmp, plan, arm, unit, seed):
    """(status, MIDI bytes or None) of one cell; crashes and timeouts are excluded."""
    folder = tmp / arm / unit
    folder.mkdir(parents=True, exist_ok=True)
    mgl = folder / "plan.mgl"
    if not mgl.exists():
        mgl.write_text(plan, encoding="utf-8")
    out = folder / f"s{seed}"
    out.mkdir(exist_ok=True)
    code, env = ctx.studio("release", "midigenesis_ws", ["export", "--input", str(mgl), "--format", "mid",
                                                         "--out", str(out), "--seed", str(seed)])
    if code is None or env is None:
        ctx.exclude(f"{arm}|{unit}|{seed}", "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), None
    mid = out / "song.mid"
    if code != 0:
        return f"refused:exit {code}", None
    if not mid.is_file():
        return "no_output", None
    if hasattr(ctx, "keep_song"):  # owner 2026-12-05: every experiment song is kept as .mid under out/
        ctx.keep_song(mid, arm, unit, seed, command=f"midigenesis_ws studio export --seed {seed}", sources=[mgl])
    return "observed", mid.read_bytes()


@lru_cache(maxsize=None)
def mde_at(n):
    """MDE (standardised shift of rho - 0.9) at family alpha 0.05 with power 0.8 for all five parameters together."""
    return stats.mde(lambda d: stats.power_wilcoxon(n, d, alpha=ALPHA)["power"] ** len(PARAMS))


def median_row(rhos):
    return stats.percentile_bootstrap_ci(rhos, stat=stats.median, effect="median rho")


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    if discover(catalog) is None:
        ctx.check("export", "missing", "no studio export in this build")
        return {"outcome": "not_estimable", "reason": "no `studio export` command in this build: nothing realised",
                "coverage": [{"param": p, "cells": "all", "status": "no_export_command"} for p in list(PARAMS) + ["cross"]]}
    seeds = list(SEEDS)
    tmp = Path(tempfile.mkdtemp(prefix="e03-"))
    try:
        return run_grid(ctx, tmp, seeds)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def run_grid(ctx, tmp, seeds):
    coverage, units, cross = [], [], []
    for song in SONGS:
        text = (ctx.root / SONG_DIR / f"{song}.mgl").read_text(encoding="utf-8")
        for param, levels in PARAMS.items():
            pts, hashes, ok, probe = [], {}, True, False
            for level in levels:
                plan, probe = edit_plan(text, param, level)
                for seed in seeds:
                    status, data = realise(ctx, tmp, plan, param, f"{song}-{num(level)}", seed)
                    value = measure(param, data) if data is not None else None
                    if status == "observed" and value is None:
                        status = "no_measure"
                    if status != "observed":
                        ok = False
                        coverage.append({"param": param, "song": song, "level": level, "seed": seed, "status": status})
                        continue
                    hashes[(level, seed)] = hashlib.sha256(data).hexdigest()
                    pts.append((level, seed, value))
            if ok:
                units.append(unit_row(param, song, levels, seeds, pts, hashes, probe))
        cells = {}
        for t in CROSS:
            for e in CROSS:
                plan, _ = edit_plan(text, "tension", t, energy=e)
                vals = []
                for seed in seeds:
                    status, data = realise(ctx, tmp, plan, "cross", f"{song}-t{num(t)}-e{num(e)}", seed)
                    if status != "observed":
                        coverage.append({"param": "cross", "song": song, "level": f"T{num(t)} E{num(e)}", "seed": seed,
                                         "status": status})
                        continue
                    vals.append(measure("energy", data))
                if len(vals) == len(seeds) and None not in vals:
                    cells[(t, e)] = stats.mean(vals)
        if len(cells) == len(CROSS) ** 2:  # OLS product-term coefficient in coded units (-1, 0, 1)
            cross.append((cells[(1.0, 1.0)] - cells[(1.0, 0.0)] - cells[(0.0, 1.0)] + cells[(0.0, 0.0)]) / 4)
    per_song = {"seeds": seeds, "units": units}
    (ctx.out_dir / "per-song.json").write_text(json.dumps(per_song, indent=1, sort_keys=True), encoding="utf-8")
    if coverage:
        return {"outcome": "not_estimable", "reason": f"{len(coverage)} cells not observed (crash, timeout, refused "
                "edit, missing output or measure)", "coverage": coverage}
    return decide(ctx, units, cross)


def unit_row(param, song, levels, seeds, pts, hashes, probe):
    if param == "tension":
        idx = tension_index([p[2] for p in pts])
        pts = [(p[0], p[1], i) for p, i in zip(pts, idx)]
    rho = stats.spearman([p[0] for p in pts], [p[2] for p in pts])
    undefined = math.isnan(rho)
    dead = [{"seed": s, "levels": [a, b]} for s in seeds for a, b in zip(levels, levels[1:])
            if hashes[(a, s)] == hashes[(b, s)]]
    return {"param": param, "song": song, "rho": 0.0 if undefined else round(rho, 9), "undefined": undefined,
            "probe": probe, "dead_zones": dead, "pairs": len(seeds) * (len(levels) - 1)}


def decide(ctx, units, cross):
    by, secondaries, one_sided = {}, [], {}
    use_sign = bool(getattr(ctx, "fallback_active", False))
    for param in PARAMS:
        rows = [u for u in units if u["param"] == param]
        rhos = [u["rho"] for u in rows]
        diffs = [r - THRESHOLD for r in rhos]
        test = stats.sign_test(diffs) if use_sign else stats.wilcoxon_signed_rank(diffs)
        dead = sum(len(u["dead_zones"]) for u in rows)
        pairs = sum(u["pairs"] for u in rows)
        ci = median_row(rhos)
        by[param] = {"median_rho": stats.median(rhos), "interval": ci["interval"], "n": len(rhos),
                     "dead_zones": dead, "dead_zone_share": round(dead / pairs, 6) if pairs else None,
                     "undefined_rho": [u["song"] for u in rows if u["undefined"]],
                     "probe_songs": sum(u["probe"] for u in rows)}
        one_sided[param] = test["p_greater"]
        secondaries.append({"id": f"E03.{'sign' if use_sign else 'wilcoxon'}.{param}", "p_raw": test["p_greater"],
                            "role": "intersection-union component of the primary (one-sided, H1 rho above 0.9)"})
        secondaries.append({"id": f"E03.permutation.{param}",
                            "p_raw": stats.permutation_test(rhos)["p_two_sided"],
                            "role": "secondary: sign-flip permutation test of rho = 0 over songs"})
    p_entry = max(one_sided.values())
    worst = min(by, key=lambda k: by[k]["median_rho"])
    n = min(b["n"] for b in by.values())
    mde = mde_at(n)
    weak = [k for k, b in by.items() if not (b["median_rho"] > THRESHOLD and one_sided[k] < ALPHA)]
    against = [k for k, b in by.items() if b["median_rho"] < 0]
    dead = {k: b["dead_zones"] for k, b in by.items() if b["dead_zones"]}
    cross_row = median_row(cross) if cross else None
    primary = {"metric": "per-song Spearman rho between set and measured parameter value; smallest per-parameter median",
               "estimate": by[worst]["median_rho"], "estimate_param": worst, "interval": by[worst]["interval"],
               "interval_method": "percentile bootstrap of the median over songs", "p_raw": p_entry,
               "test": ("sign test" if use_sign else "exact Wilcoxon signed-rank") +
                       " of rho - 0.9, largest of 5 (intersection-union)", "sided": "one-sided (greater)", "n": n,
               "mde": mde if mde is not None else 5.0,
               "mde_unit": "d (standardised shift of rho - 0.9 per parameter, power 0.8 jointly)" + (
                   "" if mde is not None else "; a lower bound: no shift up to 5 reaches power 0.8 at this n"),
               "by_param": by}
    res = {"primary": primary, "secondaries": secondaries,
           "secondary": {"rt_c16_2": {k: ("upheld" if (b["dead_zone_share"] or 0) > DEAD_ZONE_UPHELD else "not upheld")
                                      for k, b in by.items()},
                         "no_effect_share": {k: b["dead_zone_share"] for k, b in by.items()},
                         "interaction": {"metric": "TENSION x ENERGY product coefficient on mean note velocity "
                                         "(coded units, median over songs)",
                                         "estimate": cross_row["estimate"] if cross_row else None,
                                         "interval": cross_row["interval"] if cross_row else None, "songs": len(cross)}}}
    if against:
        res.update(outcome="contrary", reason="acting against its name (median rho below 0): " + ", ".join(against))
    elif p_entry < ALPHA and not weak and not dead:
        res["outcome"] = "support"
    else:
        why = []
        if weak:
            why.append("weakly controlled (rho not distinguished above 0.9): " + ", ".join(weak))
        if dead:
            why.append("dead zones remain: " + ", ".join(f"{k} {v}" for k, v in dead.items()))
        res.update(outcome="null", reason="; ".join(why))
    return res
