"""E46 performance scaling census (MG-802, R6-157): registered analysis, run by run_experiment.py (outside ctest).

A descriptive census. `studio bench run` times six per-cell stages (MGL compile, analyze-all, critic, SMF export,
MusicXML export, the full song pipeline) plus the engines over bars {8..512} x tracks {1..16} with 2 warm-ups and 30
measured iterations; the whole census runs twice on the same host (the second is the repeat, a noise figure). Primary:
least-squares slope of ln(full-pipeline median) on ln(notes) over the 35 cells, with its range over the two censuses.
Secondaries: per-stage slopes, stage shares, repeat ratios, engine medians, peak working set per invocation. Every
timing is a single-process measurement taken without load control. No test, no interval, no p, no threshold.

Outcome (spec FR-005): not_estimable (void) when a census is not observed, a stage is missing or failed, a frozen cell
is absent or the catalog has no `bench run`; support otherwise. Slopes above 1.0 in both censuses are listed only.
"""
import json
import math

import stats

GRID = "full"
ITERATIONS = 30
WARMUP = 2
BARS = (8, 16, 32, 64, 128, 256, 512)
TRACKS = (1, 2, 4, 8, 16)
STAGES = ("mgl_compile", "analyze_all", "critic", "export_smf", "export_musicxml", "pipeline")
COMPONENTS = STAGES[:-1]  # the pipeline contains the others: shares are over these five
CENSUSES = 2
TIMEOUT = 86400
LOAD = "single-process timings taken without load control"
DEVIATIONS = [
    "E46 method note: the entry asks one `studio bench run` process invocation per cell; the bench has no cell "
    "selection, so each census times all 35 cells in one process invocation.",
    "E46 method note: the entry counts seven stages; the bench reports six per-cell stages (mgl_compile, analyze_all, "
    "critic, export_smf, export_musicxml, pipeline) plus engine timings, taken as the seventh.",
    "E46 method note: per-cell peak memory, the 160 bars x 8 tracks point, the default-metric-set vs --all ablation and "
    "the R6-004 realism points cannot be measured with `studio bench run` on this build (reported not_estimable).",
    "E46 method note: the entry's contrary paper branch is never reached: the registered analysis makes no threshold "
    "comparison; stages with a slope above 1.0 in both censuses are listed under slope_above_1.",
]
NOT_MEASURABLE = {
    "peak_working_set_per_cell": "the bench reports one peak working set per invocation, not per cell",
    "point_160x8": "160 bars is not in the frozen grid the bench times",
    "metric_set_ablation": "the bench has no default-metric-set stage (analyze_all only)",
    "realism_points": "`studio bench run` takes no song, so the R6-004 songs cannot be timed by it",
}


def slope(points):
    """Least squares of ln(y) on ln(x); (slope, used, left out)."""
    used = [(x, y) for x, y in points if x > 0 and y > 0]
    out = [(x, y) for x, y in points if not (x > 0 and y > 0)]
    if len(used) < 2:
        return None, used, out
    lx, ly = [math.log(x) for x, _ in used], [math.log(y) for _, y in used]
    mx, my = sum(lx) / len(lx), sum(ly) / len(ly)
    sxx = sum((a - mx) ** 2 for a in lx)
    if sxx == 0:
        return None, used, out
    return round(sum((a - mx) * (b - my) for a, b in zip(lx, ly)) / sxx, 6), used, out


def void_reasons(n, rep):
    if rep.get("outcome") != "ok" or rep.get("failed_stages"):
        return [f"census {n}: bench outcome {rep.get('outcome')} failed stages {rep.get('failed_stages')}"]
    bad, cells = [], {(c.get("bars"), c.get("tracks")): c for c in rep.get("cells") or []}
    for b in BARS:
        for t in TRACKS:
            c = cells.get((b, t))
            if c is None:
                bad.append(f"census {n}: cell {b}x{t} absent")
                continue
            for s in STAGES:
                st = (c.get("stages") or {}).get(s)
                if not st or not st.get("ok") or not isinstance(st.get("median_ms"), (int, float)):
                    bad.append(f"census {n}: cell {b}x{t} stage {s} missing or failed")
    return bad


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    if "bench run" not in {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}:
        ctx.check("catalog", "missing", "midigenesis_ws lacks bench run")
        return {"outcome": "not_estimable", "reason": "midigenesis_ws (release) has no studio bench run",
                "coverage": [{"arm": "release", "status": "missing bench run"}]}
    params = json.dumps({"grid": GRID, "warmup": WARMUP, "iterations": ITERATIONS}, sort_keys=True)
    reports, coverage = [], []
    for n in range(1, CENSUSES + 1):
        code, env = ctx.studio("release", "midigenesis_ws", ["bench", "run", "--params", params], timeout=TIMEOUT)
        rep = (env or {}).get("result") if code == 0 else None
        if code is None or code == 1 or (code != 0 and env is None):
            ctx.exclude(f"census {n}", "timeout" if code is None else f"crash exit {code}")
            status = "excluded:timeout" if code is None else f"excluded:exit {code}"
        else:
            status = "observed" if rep else f"refused:exit {code}"
        coverage.append({"census": n, "status": status})
        if rep:
            (ctx.out_dir / f"bench-census-{n}.json").write_text(json.dumps(rep, indent=1, sort_keys=True),
                                                                encoding="utf-8")
            reports.append(rep)
    void = [f"census {c['census']}: {c['status']}" for c in coverage if c["status"] != "observed"]
    for n, rep in enumerate(reports, 1):
        void += void_reasons(n, rep)
    if void:
        return {"outcome": "not_estimable", "reason": f"void: {void[0]}" + (f" (+{len(void) - 1} more)" if
                                                                             len(void) > 1 else ""),
                "coverage": coverage + [{"void": v} for v in void]}
    first = reports[0]
    labels = {"load": LOAD, "load_note": (first.get("load") or {}).get("note"), "host": first.get("host"),
              "build": first.get("build"), "grid": first.get("grid"), "warmup": first.get("warmup"),
              "iterations": first.get("iterations"), "seed": first.get("seed")}
    rows, slopes = [f"# E46 cell medians ({LOAD}); host {json.dumps(labels['host'], sort_keys=True)}",
                    "census\tbars\ttracks\tnotes\tstage\tmedian_ms\tp95_ms\tsamples"], {}
    for s in STAGES:
        per, used, left = [], 0, []
        for n, rep in enumerate(reports, 1):
            pts = [(c["notes"], c["stages"][s]["median_ms"]) for c in rep["cells"]]
            k, u, out = slope(pts)
            per.append(k)
            used = len(u)
            left += [{"census": n, "notes": x, "median_ms": y} for x, y in out]
        ks = [k for k in per if k is not None]
        slopes[s] = {"slopes": per, "range": [min(ks), max(ks)] if ks else None, "cells_used": used, "left_out": left}
    shares, ratios = [], {}
    for n, rep in enumerate(reports, 1):
        tot = {s: sum(c["stages"][s]["median_ms"] for c in rep["cells"]) for s in COMPONENTS}
        whole = sum(tot.values())
        shares.append({s: round(v / whole, 6) if whole else None for s, v in tot.items()})
        for c in rep["cells"]:
            for s in STAGES:
                st = c["stages"][s]
                rows.append(f"{n}\t{c['bars']}\t{c['tracks']}\t{c['notes']}\t{s}\t{st['median_ms']}\t{st.get('p95_ms')}"
                            f"\t{st.get('samples')}")
    if len(reports) == 2:
        second = {(c["bars"], c["tracks"]): c for c in reports[1]["cells"]}
        for s in STAGES:
            r = [second[(c["bars"], c["tracks"])]["stages"][s]["median_ms"] / c["stages"][s]["median_ms"]
                 for c in first["cells"] if c["stages"][s]["median_ms"] > 0]
            ratios[s] = {"median": round(stats.median(r), 6) if r else None, "min": round(min(r), 6) if r else None,
                         "max": round(max(r), 6) if r else None, "cells": len(r)}
    (ctx.out_dir / "cells.tsv").write_text("\n".join(rows) + "\n", encoding="utf-8")
    above = [s for s, v in slopes.items() if all(k is not None and k > 1.0 for k in v["slopes"])]
    pipe = slopes["pipeline"]
    secondary = {
        "stage_slopes": slopes, "stage_share": shares, "repeat_ratio": ratios,
        "engines": [{e.get("id"): e.get("median_ms") for e in rep.get("engines") or []} for rep in reports],
        "peak_working_set_per_invocation": [rep.get("peak_working_set_bytes") for rep in reports],
        "slope_above_1": above, "labels": labels,
        "logical_processors": (labels["host"] or {}).get("logical_processors"),
        **{k: {"status": "not_estimable", "reason": v} for k, v in NOT_MEASURABLE.items()},
    }
    return {"outcome": "support",
            "primary": {"metric": "log-log slope of full-pipeline median wall time against note count (least squares "
                                  "over the cell medians, census 1)", "estimate": pipe["slopes"][0],
                        "range": pipe["range"], "n_units": len(first["cells"]),
                        "mde": f"not_applicable: descriptive census ({LOAD}; no interval, no p)"},
            "secondary": secondary, "coverage": coverage}
