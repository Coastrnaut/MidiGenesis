"""E03 X3b compiled-song parameter adherence (MG-784, R6-054): the step list, run by run_experiment.py.

Round 7 MG-938 moved the analysis to C++ (tools/evidence/entries/e03.cpp). This file only makes the studio calls of the
registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`--help`); without `export` nothing is realised;
2. per song, parameter (density, energy, swing, velocity, TENSION) and level one `studio plan set --probe` (MG-918, the
   old plan edit), then per seed the old `export --format mid --seed S` call and, for each realised file, `studio smf
   dump --notes` (MG-917); every realised song is kept under songs/ with its plan;
3. per song the 3 x 3 TENSION x ENERGY cells the same way.
Then `mg_evidence entry analyze --entry E03` reads the recorded results (MG-909) and writes per-song.json and the
result. Constants: `mg_evidence entry describe --entry E03`.
"""
import json
import shutil
import tempfile
from pathlib import Path

EVIDENCE_ENTRY = "E03"  # the runner reads the raw-table reason from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def num(v):
    return f"{v:g}"


def call(ctx, args, keep=True):
    """One studio call of the release build: (exit code, envelope, its MG-909 call number)."""
    code, env = ctx.studio("release", "midigenesis_ws", args, keep=keep)
    return code, env, ctx.calls


def plan(ctx, folder, args):
    """`plan set` writes folder/edit.mgl; the step list saves its text as folder/plan.mgl with write_text, as the old
    script saved its edit (same file name and platform line ends, so the export argv and kept plans are unchanged)."""
    folder.mkdir(parents=True, exist_ok=True)
    n = call(ctx, ["plan", "set", *args, "--out", str(folder / "edit.mgl")], keep=False)[2]
    if (folder / "edit.mgl").is_file():
        (folder / "plan.mgl").write_text((folder / "edit.mgl").read_text(encoding="utf-8"), encoding="utf-8")
    return n


def cells(ctx, folder, arm, unit, seeds):
    """Per seed the old export call, then `smf dump --notes` of a realised file (kept with its plan)."""
    out = []
    for seed in seeds:
        dest = folder / f"s{seed}"
        dest.mkdir(exist_ok=True)
        code, env, n = call(ctx, ["export", "--input", str(folder / "plan.mgl"), "--format", "mid", "--out", str(dest),
                                  "--seed", str(seed)])
        mid = dest / "song.mid"
        cell = {"seed": seed, "export": n, "file": mid.is_file(), "dump": None}
        if code == 0 and env is not None and mid.is_file():
            ctx.keep_song(mid, arm, unit, seed, command=f"midigenesis_ws studio export --seed {seed}",
                          sources=[folder / "plan.mgl"])
            cell["dump"] = call(ctx, ["smf", "dump", "--input", str(mid), "--notes"])[2]
        out.append(cell)
    return out


def grid(ctx, k, tmp, song):
    src = str(ctx.root / k["SONG_DIR"] / f"{song}.mgl")
    rows = []
    for param in [p for p in k["PARAM_ORDER"] if p in k["PARAMS"]]:
        for level in k["PARAMS"][param]:
            unit = f"{song}-{num(level)}"
            n = plan(ctx, tmp / param / unit, ["--input", src, "--param", param, "--value", num(level), "--probe"])
            rows.append({"param": param, "level": level, "plan_call": n,
                         "cells": cells(ctx, tmp / param / unit, param, unit, k["SEEDS"])})
    cross = []
    for t in k["CROSS"]:
        for e in k["CROSS"]:
            unit = f"{song}-t{num(t)}-e{num(e)}"
            n = plan(ctx, tmp / "cross" / unit, ["--input", src, "--param", "tension", "--value", num(t),
                                                 "--energy", num(e)])
            cross.append({"t": t, "e": e, "plan_call": n, "cells": cells(ctx, tmp / "cross" / unit, "cross", unit,
                                                                            k["SEEDS"])})
    return {"song": song, "grid": rows, "cross": cross}


def analyze(ctx):
    k = constants(ctx)
    code, env, catalog = call(ctx, ["--help"])
    found = code == 0 and env is not None and any(c["id"] == "export" for c in env["result"]["commands"])
    songs = []
    if found:
        tmp = Path(tempfile.mkdtemp(prefix="e03-"))
        try:
            songs = [grid(ctx, k, tmp, song) for song in k["SONGS"]]
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    else:
        ctx.check("export", "missing", "no studio export in this build")
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": catalog,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "songs": songs}
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
