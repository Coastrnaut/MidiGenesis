"""E11 X7b selection comparison and missingness audit (MG-782, R6-052): the step list, run by run_experiment.py.

Round 7 MG-946 moved the census to C++ (tools/evidence/entries/e11.cpp). This file only makes the studio calls of the
registered analysis, in the old order, and lists them in steps.json:
1. the studio catalog (`lab rank` must be listed, MG-720);
2. the 48 frozen pools from `mg_evidence entry step --step pools` (24 R6-004 songs x seed blocks a and b of 32 engine
   seeds); per pool its pool.json (plan and seeds, chore C28), one `studio adherence` call for the plan-level pass
   value (R6-007) and the four `studio lab rank --pool DIR --ranker R` calls in RANKERS order;
3. the research-owned paper figures (optional paper_figures.py beside this file) written into steps.json `figures`.
Then `mg_evidence entry analyze --entry E11` reads the recorded replies (MG-909) and returns the census: top-pick pass
rates, missingness, Kendall tau-b per objective pair, the non-dominated top 3 and the paper comparison. A reply without
`objectives` fails the run (chore C29). Constants: `mg_evidence entry describe --entry E11`.
"""
import json

EVIDENCE_ENTRY = "E11"  # the runner reads deviations and the raw-table reason from `entry describe`

try:  # the paper's stated figures, when research provides them: {"discordant_pools": n, "top_pass": {ranker: rate}}
    from paper_figures import FIGURES
except ImportError:
    FIGURES = None


def evidence(ctx, args):
    code, env = ctx.evidence(args)
    if code != 0:
        raise RuntimeError(f"mg_evidence {' '.join(args[:2])} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def call(ctx, args):
    """One studio call of the release build: (exit code, envelope, MG-909 call number)."""
    code, env = ctx.studio("release", "midigenesis_ws", args)
    return code, env, ctx.calls


def write_steps(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")


def analyze(ctx):
    k = {name: c["value"] for name, c in evidence(ctx, ["entry", "describe", "--entry", EVIDENCE_ENTRY])["constants"].items()}
    code, env, catalog = call(ctx, ["--help"])
    ids = {c.get("id") for c in ((env or {}).get("result") or {}).get("commands", [])} if code == 0 else set()
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "catalog_call": catalog,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "figures": FIGURES, "pools": []}
    write_steps(ctx, steps)
    if "lab rank" not in ids:
        ctx.check("lab_rank", "missing", "no studio lab rank in this build (MG-720)")
    else:
        songs, side = ctx.root / k["SONG_DIR"], ctx.root / k["SIDECAR_DIR"]
        plan = evidence(ctx, ["entry", "step", "--entry", EVIDENCE_ENTRY, "--step", "pools", "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])["result"]["pools"]
        for pool in plan:
            pool_dir = ctx.out_dir / "pools" / pool["id"]
            pool_dir.mkdir(parents=True, exist_ok=True)
            song = songs / f"{pool['song']}.mgl"
            (pool_dir / "pool.json").write_text(json.dumps({"plan": song.as_posix(), "seeds": pool["seeds"]}, indent=1),
                                                encoding="utf-8")
            row = {"id": pool["id"], "rank_calls": {}}
            row["adherence_call"] = call(ctx, ["adherence", "--plan", str(song), "--brief",
                                               str(side / f"{pool['song']}.targets.json"), "--input", str(song)])[2]
            for ranker in k["RANKERS"]:
                row["rank_calls"][ranker] = call(ctx, ["lab", "rank", "--pool", str(pool_dir), "--ranker", ranker])[2]
            steps["pools"].append(row)
    write_steps(ctx, steps)
    return evidence(ctx, ["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                          "--mode", ctx.mode])["result"]
