"""E46 performance scaling census (MG-802, R6-157): the step list, run by run_experiment.py (outside ctest).

Round 7 MG-949 moved the analysis to C++ (tools/evidence/entries/e46.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the catalog (`--help`): without `bench run` no further call;
2. CENSUSES times `midigenesis_ws bench run --params {"grid": GRID, "iterations": ITERATIONS, "warmup": WARMUP}`
   (timeout TIMEOUT seconds): the bench times six per-cell stages (MGL compile, analyze-all, critic, SMF export,
   MusicXML export, the full song pipeline) plus the engines over BARS x TRACKS; the second census is the repeat.
Then `mg_evidence entry analyze --entry E46` reads the recorded replies, writes bench-census-N.json and cells.tsv and
returns the result.

A descriptive census taken without load control: no test, no interval, no p, no threshold. Primary: least-squares
slope of ln(full-pipeline median) on ln(notes) over the cells, with its range over the censuses. Secondaries: per-stage
slopes, stage shares, repeat ratios, engine medians, peak working set per invocation, the labels. Outcome, decided by
the C++ analysis:
- not_estimable (void): no release binaries, no `bench run`, a census not observed, a stage missing or failed, a frozen
  cell absent;
- support otherwise (slopes above 1.0 in every census are listed only).
Constants: `mg_evidence entry describe --entry E46` (GRID, ITERATIONS, WARMUP, BARS and TRACKS, overridable in test
mode only; STAGES, COMPONENTS, CENSUSES, TIMEOUT, LOAD, NOT_MEASURABLE; the four method notes). A test run bounds the
grid (the smoke grid, 2 iterations); the registered census is never run inside ctest.
"""
import json

EVIDENCE_ENTRY = "E46"  # the runner reads deviations from `entry describe`


def catalog_has(ctx, command):
    """The catalog call; True when the build lists the command (the old `--help` check)."""
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    return ctx.calls, command in have


def bench_params(k):
    """The bench parameters as the old script wrote them (sorted keys)."""
    return json.dumps({"grid": k["GRID"], "warmup": k["WARMUP"], "iterations": k["ITERATIONS"]}, sort_keys=True)


def analyze(ctx):
    """The catalog and the censuses; steps.json names the call number of each (row O10: the analysis reads only those
    recorded replies)."""
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    if "release" not in ctx.bin_dirs:
        return ctx.entry_analyze(EVIDENCE_ENTRY, {"release": False})
    help_call, ok = catalog_has(ctx, "bench run")
    steps = {"release": True, "help_call": help_call}
    if not ok:
        ctx.check("catalog", "missing", "midigenesis_ws lacks bench run")
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    params = bench_params(k)
    steps["census_calls"] = []
    for _ in range(k["CENSUSES"]):
        ctx.studio("release", "midigenesis_ws", ["bench", "run", "--params", params], timeout=k["TIMEOUT"])
        steps["census_calls"].append(ctx.calls)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
