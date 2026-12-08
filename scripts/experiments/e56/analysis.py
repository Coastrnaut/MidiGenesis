"""E56 descriptive re-analysis of the MG-286 recorded arms (MG-811, R6-198): the step list, run by run_experiment.py.

Round 7 MG-944 moved the analysis to C++ (tools/evidence/entries/e56.cpp). This file only makes the studio calls of
the registered analysis, in the old order, lists each call with its unit and step in steps.json, and asks
`mg_evidence entry analyze --entry E56 --stage plan` what to realise:
1. the recorded MG-286 sources absent from this checkout (corpus.missing_local_sources, as E04, E29, E57 and E58);
   when none is absent, the recorded cells through `studio corpus read --kind cell` (the R6-220 loader in C++, every
   plan file checked against its cell's mgl_sha256); stage plan gives the accepted cells with their brief text (the
   prompt's stated tempo, metre and key from the R6-220 sidecar) and the A4 cells sharing an accepted plan, or the
   not_estimable result when sources are absent (no studio call then);
2. per accepted cell `snapshot` with its cell seed and, when it wrote the SMF, `adherence --brief` (R6-007);
3. per A4 cell sharing an accepted claude-direct-mgl plan, the MG-281 refinement `lab critique-loop --mode a1`.
Then the full analysis replays the old exclusion rules over the recorded calls: verdicts (tempo and metre from
plan_vs_brief, the key from the notes-only realised key), prompt-level ITT and per-protocol rates per arm, the
within-provider pairings (Hodges-Lehmann shift and percentile bootstrap interval; no test, no p), A4, the census, the
X8 rows, cells.json, arms.json, x8.json and the outcome. Claude and local tables are never pooled. Constants and the
three method notes: `mg_evidence entry describe --entry E56`. Rules: specs/811-*/ and
specs/944-mg-944-migrate-e56-e58-to-cli/.
"""
import json
import shutil
import tempfile
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E56"  # the runner reads constants and deviations from `entry describe`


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
    tmp = Path(tempfile.mkdtemp(prefix="e56-"))
    try:
        for r in plan["cells"]:
            p = ctx.root / r["plan_file"]
            brief = tmp / f"brief-{r['prompt']}.json"
            brief.write_text(r["brief_text"], encoding="utf-8")
            out = tmp / f"{len(list(tmp.iterdir())):05d}.mid"  # numbered by the files already there, as before
            code = call(ctx, steps, "snapshot", ["snapshot", "--input", str(p), "--seed", str(r["seed"]),
                                                 "--out", str(out), "--overwrite"], r["id"])
            if code == 0 and out.is_file():
                call(ctx, steps, "adherence", ["adherence", "--plan", str(p), "--brief", str(brief),
                                               "--score", str(out)], r["id"])
        for r in plan["a4"]:
            call(ctx, steps, "a4", ["lab", "critique-loop", "--song", str(ctx.root / r["song"]), "--compile-seed",
                                    str(r["seed"]), "--seed", str(r["seed"]), "--mode", "a1"], r["id"])
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return entry(ctx, steps)
