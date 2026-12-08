"""E14 mocked provider fault grid (MG-777, R6-033): the step list, run by run_experiment.py.

7 fault types x 3 retry policies on the mock provider (R6-032 fault schedules). Round 7 MG-947 moved the analysis to
C++ (tools/evidence/entries/e14.cpp). This file only makes the studio calls of the registered analysis, in the old
order, and lists them in steps.json:
1. the catalog (`--help`); `entry step --step grid` names the catalogued command that reaches a provider and its
   retry-policy option (or the check to record), the mock script of each fault and the arguments of each cell;
2. per cell one provider request `midigenesis_ws studio ... --provider mock:<script> --retry-policy <policy> --out
   run-<i>.json`, run once and then REPEATS more times as a separate determinism check (never extra trials); a timeout
   or crash ends the cell. Each --out run manifest is kept in inputs/ with its sha256.
Then `mg_evidence entry analyze --entry E14` reads the recorded replies (MG-909), compares each cell with the frozen
expected-state table (specs/777-mg-777-e14-mocked-provider-fault-grid/contracts/e14-grid.md) and returns the result.
Mocks only: no real provider, no network, 0 USD. Constants: `mg_evidence entry describe --entry E14`.
"""
import hashlib
from pathlib import Path

EVIDENCE_ENTRY = "E14"


def keep(ctx, src, name):
    """Copy a file a studio call wrote into the run folder; its {path, sha256} for steps.json (None when absent)."""
    if not src.is_file():
        return None
    dest = ctx.out_dir / "inputs" / name
    dest.parent.mkdir(parents=True, exist_ok=True)
    data = src.read_bytes()
    dest.write_bytes(data)
    return {"path": dest.relative_to(ctx.out_dir).as_posix(), "sha256": hashlib.sha256(data).hexdigest()}


def run_cell(ctx, cell, out_option, repeats):
    """One cell: the request once plus REPEATS times, stopping at the first timeout or crash."""
    outdir = Path(cell["outdir"])
    outdir.mkdir(parents=True, exist_ok=True)
    row = {"cell": cell["cell"], "runs": []}
    for i in range(1 + repeats):
        out = outdir / f"run-{i}.json"
        extra = [out_option, str(out)] if out_option else []
        code, env = ctx.studio("release", "midigenesis_ws", cell["args"] + extra)
        row["runs"].append({"call": ctx.calls,
                            "out": keep(ctx, out, f"{outdir.name}-run-{i}.json") if out_option else None})
        if code is None or env is None:  # pre-declared technical failure: timeout or crash
            break
    return row


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    steps = {"root": str(ctx.root), "no_binaries": not ctx.bin_dirs.get("release"), "help_call": None,
             "out_dir": str(ctx.out_dir), "song": "", "cells": []}
    if steps["no_binaries"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    ctx.studio("release", "midigenesis_ws", ["--help"])
    steps["help_call"] = ctx.calls
    songs = sorted((ctx.root / "tests/fixtures/r6/main/songs").glob("*.mgl"))
    steps["song"] = str(songs[0]) if songs else ""
    grid = ctx.entry_step(EVIDENCE_ENTRY, "grid", steps)
    if grid["check"]:
        ctx.check(*grid["check"])
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    sched_dir = ctx.out_dir / "schedules"
    sched_dir.mkdir(parents=True, exist_ok=True)
    for fault, text in grid["scripts"].items():
        (sched_dir / f"e14-{fault}.json").write_text(text, encoding="utf-8")
    for cell in grid["cells"]:
        steps["cells"].append(run_cell(ctx, cell, grid["adapter"]["out_option"], k["REPEATS"]))
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
