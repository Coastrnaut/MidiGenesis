"""E44 effective number of metrics on untouched realisations (MG-801, R6-149): the step list, run by run_experiment.py.

Round 7 MG-939 moved the analysis to C++ (tools/evidence/entries/e44.cpp). This file only makes the studio calls of
the registered analysis, in the old order and with the old timeout, and lists them in steps.json:
1. the studio catalog (`--help`); without `validity matrix` nothing is realised;
2. per R6-004 song, run seed and MG-897 engine family one `studio validity matrix --input SONG --seed S
   --engine-family F` (timeout 300 s);
3. `mg_evidence entry step --entry E44 --step gate` says whether the old script reached the recorded-plan stratum
   (2 songs and 2 metrics left, and the duplicated-metric control clusters); only then the accepted recorded plans,
   chosen by the R6-220 loader (corpus.py; research K5: no C++ selection command on main), are realised once each
   with `validity matrix --input PLAN --seed 20261203`.
Then `mg_evidence entry analyze --entry E44` writes realisations.json, matrix.json and the result.
Constants and deviations: `mg_evidence entry describe --entry E44`.
"""
import json

import corpus

EVIDENCE_ENTRY = "E44"  # the runner reads deviations from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def matrix(ctx, k, path, seed, family=None):
    """One `validity matrix` call with the old arguments and timeout: its MG-909 call number."""
    extra = ["--engine-family", family] if family else []
    ctx.studio("release", "midigenesis_ws", ["validity", "matrix", "--input", str(path), "--seed", str(seed)] + extra,
               timeout=k["TIMEOUT"])
    return ctx.calls


def recorded(ctx, k):
    """The accepted recorded plans through the R6-220 loader (realised here), or the loader's not_estimable record."""
    try:
        missing = corpus.missing_local_sources(ctx.root)
        if missing:
            return {"status": "not_estimable", "missing_sources": missing,
                    "reason": f"recorded sources absent from this checkout ({len(missing)})"}
        cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    except (OSError, ValueError, corpus.LoaderError) as e:
        return {"status": "not_estimable", "reason": f"corpus not readable: {type(e).__name__}"}
    plans = []
    for r in sorted((r for r in cells if r["grade"] == "bindable"), key=lambda r: r["id"]):
        plans.append({"id": r["id"], "arm": r["arm"], "provider": r["provider"], "label": r["label"],
                      "call": matrix(ctx, k, ctx.root / r["plan_file"], k["PLAN_SEED"])})
    return {"plans": plans}


def write_steps(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")


def evidence(ctx, args):
    code, env = ctx.evidence(args)
    if code != 0:
        raise RuntimeError(f"mg_evidence {' '.join(args[:2])} --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]


def analyze(ctx):
    k = constants(ctx)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY,
             "release": "release" in ctx.bin_dirs,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "catalog_call": None, "songs": [], "reals": [], "recorded": None}
    if steps["release"]:
        code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
        steps["catalog_call"] = ctx.calls
        if "validity matrix" in {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}:
            songs = sorted((ctx.root / k["SONGS"]).glob("*.mgl"))
            steps["songs"] = [p.stem for p in songs]
            steps["reals"] = [{"unit": p.stem, "seed": s, "family": f, "call": matrix(ctx, k, p, s, f)}
                              for p in songs for s in k["SEEDS"] for f in k["FAMILIES"]]
            write_steps(ctx, steps)
            gate = evidence(ctx, ["entry", "step", "--entry", EVIDENCE_ENTRY, "--step", "gate", "--run", str(ctx.out_dir),
                                  "--run-id", ctx.run_id])
            if gate["continue"]:
                steps["recorded"] = recorded(ctx, k)
        else:
            ctx.check("catalog", "missing", "validity matrix")
    write_steps(ctx, steps)
    return evidence(ctx, ["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                          "--mode", ctx.mode])["result"]
