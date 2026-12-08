"""E01 X1b local determinism census and /fp ablation (MG-772, R6-022): the step list, run by run_experiment.py.

Round 7 MG-939 moved the analysis to C++ (tools/evidence/entries/e01.cpp). This file only makes the studio calls of
the registered analysis, in the old order and with the old process options, and lists them in steps.json:
1. the catalog of each arm's program (`--help`) and the build labels (`reproduce --mgl <first unit> --seed S`);
2. per census unit (engine fixtures, the 24 R6-004 songs) and seed, `studio snapshot` in the four arms (release, its
   repeat, core-release through midigenesis_studio_core, fp-fast-probe), then the five RT-C20-1 perturbations of
   release (environment, working directory, a plan copy under a path with spaces), and `studio metrics` in release and
   core-release;
3. one declared `studio smf diff --what events` (MG-917) per compared pair whose two files were written.
Then `mg_evidence entry analyze --entry E01` writes hashes-<config>.tsv, mismatches.json and the result.
Constants: `mg_evidence entry describe --entry E01`.
"""
import json
import shutil
import tempfile
from pathlib import Path

EVIDENCE_ENTRY = "E01"


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def realise(ctx, k, tmp, arm, config, program, u, seed, perturbation=None):
    """One snapshot with the old options: {call, file} and the written file (or None)."""
    env, other_cwd, spaced = k["PERTURBATIONS"].get(perturbation, ({}, False, False))
    folder = tmp / ("path with spaces" if spaced else "smf") / (perturbation or arm)
    folder.mkdir(parents=True, exist_ok=True)
    plan = u["file"]
    if spaced:
        plan = folder / u["file"].name
        shutil.copyfile(u["file"], plan)
    out = folder / f"{u['unit']}_s{seed}.mid"
    cwd = None
    if other_cwd:
        cwd = tmp / "other working directory"
        cwd.mkdir(exist_ok=True)
    code, _ = ctx.studio(config, program, ["snapshot", "--input", str(plan), "--seed", str(seed), "--out", str(out),
                                           "--overwrite"], env=env or None, cwd=cwd, label=perturbation)
    written = code == 0 and out.is_file()
    return {"call": ctx.calls, "file": out.is_file()}, (out if written else None)


def diff(ctx, a, b):
    """The declared pair comparison (only when both files were written)."""
    if a is None or b is None:
        return None
    ctx.studio("release", "midigenesis_ws", ["smf", "diff", "--a", str(a), "--b", str(b), "--what", "events"])
    return ctx.calls


def unit_seed(ctx, k, tmp, have, u, seed):
    cell, files = {"seed": seed, "arms": {}, "diffs": {}, "perturbations": [], "metrics": {}}, {}
    for arm, cfg, prog in k["ARMS"]:
        if cfg in have:
            cell["arms"][arm], files[arm] = realise(ctx, k, tmp, arm, cfg, prog, u, seed)
            if arm != "release":
                cell["diffs"][arm] = diff(ctx, files.get("release"), files[arm])
    if files.get("release") is not None:
        for name in k["PERTURBATION_ORDER"]:
            p, f = realise(ctx, k, tmp, "release", "release", "midigenesis_ws", u, seed, perturbation=name)
            cell["perturbations"].append(dict(p, diff=diff(ctx, files["release"], f)))
    for cfg, prog in (("release", "midigenesis_ws"), ("core-release", "midigenesis_studio_core")):
        ctx.studio(cfg, prog, ["metrics", "--mgl", str(u["file"]), "--seeds", str(seed)])
        cell["metrics"][cfg] = ctx.calls
    return cell


def analyze(ctx):
    k = constants(ctx)
    have = sorted(cfg for cfg in ("release", "core-release", "fp-fast-probe") if cfg in ctx.bin_dirs)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "have": have,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "catalogs": [], "labels": [], "units": []}
    if "release" in have and "core-release" in have and catalogs(ctx, k, have, steps):
        us = [{"unit": f.stem, "kind": "engine_fixture", "file": f} for d in k["ENGINE_DIRS"]
              for f in sorted((ctx.root / d).glob("*.mgl"))]
        us += [{"unit": s, "kind": "r6_song", "file": ctx.root / k["SONGS"] / f"{s}.mgl"} for s in k["SONG_IDS"]]
        for _, cfg, prog in k["ARMS"]:
            if cfg in have:
                ctx.studio(cfg, prog, ["reproduce", "--mgl", str(us[0]["file"]), "--seed", str(ctx.seeds[0])])
                steps["labels"].append({"cfg": cfg, "call": ctx.calls})
        tmp = Path(tempfile.mkdtemp(prefix="e01-"))
        try:
            for u in us:
                cells = [unit_seed(ctx, k, tmp, have, u, s) for s in ctx.seeds[:k["N_SEEDS"]]]
                steps["units"].append({"unit": u["unit"], "kind": u["kind"], "seeds": cells})
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]


def catalogs(ctx, k, have, steps):
    """Each present arm's catalog, in the old order; False at the first program that lacks a command."""
    for _, cfg, prog in k["ARMS"]:
        if cfg in have:
            code, cat = ctx.studio(cfg, prog, ["--help"])
            steps["catalogs"].append({"cfg": cfg, "prog": prog, "call": ctx.calls})
            ids = {c["id"] for c in cat["result"]["commands"]} if code == 0 and cat is not None else set()
            if not all(c in ids for c in k["COMMANDS"]):
                ctx.check("catalog", "missing", f"{prog} ({cfg}) lacks a command")
                return False
    return True
