"""E58 recorded-plan re-analysis (MG-813, R6-222): the step list, run by run_experiment.py.

Round 7 MG-944 moved the analysis to C++ (tools/evidence/entries/e58.cpp). This file only makes the studio calls of
the registered analysis, in the old order, lists each call with its unit and step in steps.json, and asks
`mg_evidence entry analyze --entry E58 --stage plan` what to realise:
1. the recorded MG-286 sources absent from this checkout (corpus.missing_local_sources, as E04, E29 and E57); when
   none is absent, the recorded cells through `studio corpus read --kind cell` (the R6-220 loader in C++, every plan
   file checked against its cell's mgl_sha256); stage plan gives the accepted cells and the engine seeds, or the
   not_estimable result when sources are absent (no studio call then);
2. per accepted plan `snapshot` with its cell seed (the SMF hash comes from the snapshot result);
3. per engine seed (the run's first five) `metrics` (R6-005), `snapshot` and, when it wrote the SMF, `adherence` (R6-007).
Then the full analysis replays the old exclusion rule over the recorded calls: drift rows and their causes (a) CADENCE,
(b) ENERGY or DENSITY ((c) and (d) not testable), grammar keyword use per arm, the repair funnel over every cell, the
variance split per provider (never pooled), drift-causes.json, constructs.json, funnel.json, variance.json and the
outcome. Counts, proportions and point values only: no test, no interval, no p. Constants and the three method notes:
`mg_evidence entry describe --entry E58`. Rules: specs/813-*/ and specs/944-mg-944-migrate-e56-e58-to-cli/.
"""
import json
import shutil
import tempfile
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E58"  # the runner reads constants and deviations from `entry describe`


def call(ctx, steps, step, args, unit):
    """One studio call, listed in steps.json with its step and unit; returns the exit code."""
    code, _ = ctx.studio("release", "midigenesis_ws", args)
    steps["calls"].append({"call": ctx.calls, "unit": unit, "step": step})
    return code


def entry(ctx, steps, *extra):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode, *extra])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]


def realise(ctx, steps, tmp, plan, seed, unit):
    """`snapshot` into the temp folder (NNNNN.mid by the files already there); the SMF path when written."""
    out = tmp / f"{len(list(tmp.iterdir())):05d}.mid"
    code = call(ctx, steps, "snapshot", ["snapshot", "--input", str(plan), "--seed", str(seed), "--out", str(out),
                                         "--overwrite"], unit)
    return out if code == 0 and out.is_file() else None


def analyze(ctx):
    ctx.out_dir.mkdir(parents=True, exist_ok=True)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "calls": [],
             "missing": corpus.missing_local_sources(ctx.root),
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"}}
    if not steps["missing"]:
        call(ctx, steps, "corpus", ["corpus", "read", "--root", str(ctx.root), "--kind", "cell"], "corpus")
    plan = entry(ctx, steps, "--stage", "plan")
    if plan["stop"]:
        ctx.check(*plan["check"])
        return plan["stop"]
    tmp = Path(tempfile.mkdtemp(prefix="e58-"))
    try:
        for r in plan["accepted"]:
            p = ctx.root / r["plan_file"]
            realise(ctx, steps, tmp, p, r["seed"], r["id"])
            for s in plan["seeds"]:  # part 4
                call(ctx, steps, "metrics", ["metrics", "--mgl", str(p), "--seeds", str(s)], f"{r['id']}|metrics {s}")
                out = realise(ctx, steps, tmp, p, s, f"{r['id']}|seed {s}")
                if out is not None:
                    call(ctx, steps, "adherence", ["adherence", "--plan", str(p), "--score", str(out)],
                         f"{r['id']}|adherence {s}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return entry(ctx, steps)
