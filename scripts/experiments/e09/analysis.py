"""E09 seed variance of metrics and composite (MG-780, R6-050): the step list, run by run_experiment.py.

Round 7 MG-946 moved the analysis to C++ (tools/evidence/entries/e09.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`lab rank` and `metrics` must be listed);
2. the BRIEFS plans copied into <run>/pool;
3. per seed one `studio lab rank --pool <run>/pool --ranker composite --compile-seed S` (the composite of every plan,
   MG-720) and per brief one `studio metrics --input SONG --seeds S`, whatever the rank reply.
Then `mg_evidence entry analyze --entry E09` reads the recorded replies (MG-909) and writes per-metric.json and the
result: ICC(1) of the composite with a brief-cluster bootstrap, per-metric ICC and seed SD, the seed-insensitive briefs
and the related-pair sensitivity. Constants: `mg_evidence entry describe --entry E09`.
"""
import json
import shutil

EVIDENCE_ENTRY = "E09"  # the runner reads deviations and the raw-table reason from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, args):
    """One studio call of the release build: (exit code, envelope, MG-909 call number)."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ctx.calls


def write_steps(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")


def analyze(ctx):
    k = constants(ctx)
    code, env, catalog = call(ctx, ["--help"])
    ids = {c.get("id") for c in ((env or {}).get("result") or {}).get("commands", [])} if code == 0 else set()
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": catalog,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "seeds": []}
    missing = [c for c in ("lab rank", "metrics") if c not in ids]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
    else:
        pool = ctx.out_dir / "pool"
        pool.mkdir(parents=True, exist_ok=True)
        for b in k["BRIEFS"]:
            shutil.copyfile(ctx.root / k["SONGS"] / f"{b}.mgl", pool / f"{b}.mgl")
        for seed in k["SEEDS"]:
            cell = {"seed": seed, "rank_call": call(ctx, ["lab", "rank", "--pool", str(pool), "--ranker", "composite",
                                                          "--compile-seed", str(seed)])[2], "metrics": {}}
            for b in k["BRIEFS"]:
                cell["metrics"][b] = call(ctx, ["metrics", "--input", str(ctx.root / k["SONGS"] / f"{b}.mgl"),
                                                "--seeds", str(seed)])[2]
            steps["seeds"].append(cell)
    write_steps(ctx, steps)
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
