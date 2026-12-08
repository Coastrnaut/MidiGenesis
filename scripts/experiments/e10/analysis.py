"""E10 composite exploitation probe (MG-781, R6-051): the step list, run by run_experiment.py.

Round 7 MG-946 moved the analysis to C++ (tools/evidence/entries/e10.cpp). This file only makes the calls of the
registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`adherence`) and the legacy `midigenesis --help` (`campaign` with `--guard`; the help text goes
   into steps.json, since the legacy CLI is not a recorded studio call);
2. `mg_evidence entry step --step campaigns` writes campaigns/<arm>.json from the R6-004 sidecars and the frozen
   genre-to-preset map (start, random, unguarded, guarded);
3. per arm the legacy `midigenesis campaign CFG --dir runs/<arm> --guard on|off` (MG-671), then per song and seed with
   a readable job (result.json and best.mid) the kept best.mid and one `studio adherence --plan --brief --score`.
Then `mg_evidence entry analyze --entry E10` reads the job results and the recorded replies (MG-909) and writes
raw.json, cells.json and the result: per-song exploit share unguarded minus random (exact Wilcoxon, Hodges-Lehmann
shift), the guarded secondaries and the McNemar contrast. Constants and deviations: `entry describe --entry E10`.
"""
import json
import os

EVIDENCE_ENTRY = "E10"  # the runner reads deviations and the raw-table reason from `entry describe`


def evidence(ctx, args):
    code, env = ctx.evidence(args)
    if code != 0:
        raise RuntimeError(f"mg_evidence {' '.join(args[:2])} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def write_steps(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")


def readable(job):
    """The old test of a job: its result.json parses and best.mid exists."""
    try:
        json.loads((job / "result.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return False
    return (job / "best.mid").is_file()


def analyze(ctx):
    k = {name: c["value"] for name, c in evidence(ctx, ["entry", "describe", "--entry", EVIDENCE_ENTRY])["constants"].items()}
    code, env = ctx.studio("release", "midigenesis_ws", ["--help"])
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": ctx.calls,
             "root": os.path.relpath(ctx.root, ctx.out_dir).replace(os.sep, "/"),
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "arms": {}}
    ids = {c.get("id") for c in ((env or {}).get("result") or {}).get("commands", [])} if code == 0 else set()
    hcode, text = ctx.legacy("release", ["--help"])
    steps["legacy_help"] = {"exit": hcode if hcode is not None else "timeout", "text": text}
    write_steps(ctx, steps)
    if "adherence" not in ids or "campaign" not in (text or "") or "--guard" not in (text or ""):
        missing = (["studio adherence"] if "adherence" not in ids else []) + \
                  (["midigenesis campaign --guard"] if "campaign" not in (text or "") or "--guard" not in (text or "") else [])
        ctx.check("catalog", "missing", ", ".join(missing))
    else:
        evidence(ctx, ["entry", "step", "--entry", EVIDENCE_ENTRY, "--step", "campaigns", "--run", str(ctx.out_dir),
                       "--mode", ctx.mode])
        for arm in k["ARM_ORDER"]:
            cfg, run_dir = ctx.out_dir / "campaigns" / f"{arm}.json", ctx.out_dir / "runs" / arm
            guard = k["ARMS"][arm]["guard"]
            code, _ = ctx.legacy("release", ["campaign", cfg, "--dir", run_dir, "--guard", guard])
            row = {"exit": code if code is not None else "timeout", "cells": {}}
            for song in k["SONG_IDS"]:
                for seed in k["SEEDS"]:
                    job = run_dir / "jobs" / f"{song}-s{seed}"
                    row["cells"][f"{song}-s{seed}"] = None
                    if readable(job):
                        ctx.keep_song(job / "best.mid", arm, song, seed,
                                      command=f"midigenesis campaign {arm}.json --guard {guard}")
                        ctx.studio("release", "midigenesis_ws", [
                            "adherence", "--plan", ctx.root / k["SONGS"] / f"{song}.mgl", "--brief",
                            ctx.root / k["SIDECARS"] / f"{song}.targets.json", "--score", job / "best.mid"])
                        row["cells"][f"{song}-s{seed}"] = ctx.calls
            steps["arms"][arm] = row
    write_steps(ctx, steps)
    return evidence(ctx, ["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                          "--mode", ctx.mode])["result"]
