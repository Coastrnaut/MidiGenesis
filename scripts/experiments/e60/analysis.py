"""E60 X4c stale-base refusal on planted edit cases (MG-816, R6-225): the step list, run by run_experiment.py.

A by-construction check. Round 7 MG-947 moved the analysis to C++ (tools/evidence/entries/e60.cpp). This file only
makes the studio calls of the registered analysis, in the old order, and lists them in steps.json:
1. the frozen case set (cases.json beside this file) checked against make_cases() (`entry step --step cases`);
2. per workspace (8 R6-004 songs) `midigenesis_ws import` (the runner's workspace_import);
3. per case `studio info`, `studio snapshot --out song.json` (kept in inputs/ with its sha256), the edit plan from
   `entry step --step plan`, then for stale classes the intervening `studio edit apply` (stop when it fails) and the
   case's `studio edit apply --ops FILE --base-revision BASE` (R6-067).
Then `mg_evidence entry analyze --entry E60` reads the recorded replies (MG-909), writes cases.json and
cases-result.json and returns the result. Constants: `mg_evidence entry describe --entry E60`.
"""
import hashlib
import shutil
import tempfile
from pathlib import Path

EVIDENCE_ENTRY = "E60"


def keep(ctx, src, name):
    """Copy a file a studio call wrote into the run folder; its {path, sha256} for steps.json (None when absent)."""
    if not src.is_file():
        return None
    dest = ctx.out_dir / "inputs" / name
    dest.parent.mkdir(parents=True, exist_ok=True)
    data = src.read_bytes()
    dest.write_bytes(data)
    return {"path": dest.relative_to(ctx.out_dir).as_posix(), "sha256": hashlib.sha256(data).hexdigest()}


def edit(ctx, ws, tmp, ops_text, base, tag):
    ops = tmp / f"ops-{tag}.json"
    ops.write_text(ops_text, encoding="utf-8")
    code, _ = ctx.studio("release", "midigenesis_ws", ["edit", "apply", "--project", str(ws), "--ops", str(ops),
                                                       "--base-revision", base])
    return code, ctx.calls


def run_case(ctx, steps, ws, tmp, case):
    row = {"case": case["case"], "intervening_call": None, "target_call": None}
    steps["workspaces"][-1]["cases"].append(row)
    ctx.studio("release", "midigenesis_ws", ["info", "--project", str(ws)])
    row["info_call"] = ctx.calls
    snap = tmp / "song.json"
    ctx.studio("release", "midigenesis_ws", ["snapshot", "--project", str(ws), "--out", str(snap), "--overwrite"])
    row["snapshot_call"] = ctx.calls
    row["snapshot"] = keep(ctx, snap, f"{case['case']}.song.json")
    plan = ctx.entry_step(EVIDENCE_ENTRY, "plan", steps)
    if plan.get("status"):
        return
    if plan["intervening"] is not None:
        code, row["intervening_call"] = edit(ctx, ws, tmp, plan["intervening"], plan["base"],
                                             case["case"] + "-intervening")
        if code != 0:
            return
    _, row["target_call"] = edit(ctx, ws, tmp, plan["target"], plan["base"], case["case"])


def analyze(ctx):
    k = ctx.entry_constants(EVIDENCE_ENTRY)
    steps = {"root": str(ctx.root), "no_binaries": "release" not in ctx.bin_dirs, "workspaces": []}
    if steps["no_binaries"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    frozen = ctx.entry_step(EVIDENCE_ENTRY, "cases", steps)
    if not frozen["ok"]:
        return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
    tmp = Path(tempfile.mkdtemp(prefix="e60-"))
    try:
        for song in k["SONG_IDS"]:
            ws, wtmp = tmp / f"ws-{song}", tmp / f"t-{song}"
            wtmp.mkdir()
            code, env = ctx.workspace_import("release", ctx.root / k["SONGS"] / f"{song}.mgl", ws, k["SEED"])
            steps["workspaces"].append({"song": song, "import": {"exit": code, "envelope_none": env is None},
                                        "cases": []})
            if code != 0:
                continue
            for case in [c for c in frozen["cases"] if c["workspace"] == song]:
                run_case(ctx, steps, ws, wtmp, case)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return ctx.entry_analyze(EVIDENCE_ENTRY, steps)
