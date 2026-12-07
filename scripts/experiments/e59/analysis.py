"""E59 trivial-generator controls for the headline metrics (MG-815, R6-223): the step list, run by run_experiment.py.

Round 7 MG-934 moved the analysis to C++ (tools/evidence/entries/e59.cpp). This file only makes the studio calls of
the registered analysis, in the old order, and lists them in steps.json:
1. the 24 R6-004 songs realised to SMF (`studio snapshot --seed 20261203`);
2. per song, generator and seed one control written by `studio lab control` (MG-919; generator chord is kind constant)
   at the song's length, tempo and metre, kept in songs/ before any score;
3. `studio metrics card --all` (directions), then every file scored with `studio analyze --all --composite --input
   FILE.mid` (research ruling 2026-12-07: the runner passes --composite, MG-895; deviation D9);
4. the accepted recorded plans of each provider (R6-220 loader, corpus.py) realised with their cell seed and scored.
Then `mg_evidence entry analyze --entry E59` reads the recorded results (MG-909) and writes controls.json,
per-metric.json and the result. Constants and deviations: `mg_evidence entry describe --entry E59`.
"""
import json

import corpus

EVIDENCE_ENTRY = "E59"  # the runner reads deviations and the raw-table reason from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, args, keep=True):
    """One studio call of the release build: (exit 0, its MG-909 call number)."""
    code, _ = ctx.studio("release", "midigenesis_ws", args, keep=keep)
    return code == 0, ctx.calls


def realise(ctx, source, seed, out):
    out.parent.mkdir(parents=True, exist_ok=True)
    ok, n = call(ctx, ["snapshot", "--input", str(source), "--seed", str(seed), "--out", str(out), "--overwrite"])
    return ok and out.is_file(), n


def score(ctx, unit):
    if unit["ok"]:
        unit["calls"]["analyze"] = call(ctx, ["analyze", "--all", "--composite", "--input",
                                              str(ctx.out_dir / unit["path"])])[1]


def recorded_plans(ctx, first):
    """The loader's accepted plans per provider, realised and scored; `first` = coverage rows before them."""
    try:
        missing = corpus.missing_local_sources(ctx.root)
    except (OSError, ValueError) as e:
        return {"absent_reason": f"no corpus sources file in this root ({type(e).__name__})", "entries": []}
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return {"absent_reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is "
                                 "synthesised", "entries": []}
    entries = []
    for r in corpus.load(ctx.root).iter_records("cell"):
        if r["arm"] not in corpus.LLM_ARMS:
            continue
        if r["reason"] == "mgl_sha256_mismatch":
            ctx.exclude(r["id"], "plan file sha256 differs from its cell")
            entries.append({"set": r["provider"], "unit": r["id"], "status": "excluded:mgl_sha256_mismatch"})
            continue
        if r["grade"] != "bindable":
            continue
        out = ctx.out_dir / "recorded" / f"{first + len(entries):05d}.mid"
        ok, n = realise(ctx, ctx.root / r["plan_file"], r["seed"], out)
        plan = {"set": r["provider"], "unit": r["id"], "cluster": r["prompt"], "model": r.get("model"), "ok": ok,
                "path": out.relative_to(ctx.out_dir).as_posix(), "calls": {"snapshot": n, "analyze": None}}
        score(ctx, plan)
        entries.append(plan)
    return {"absent_reason": None, "entries": entries}


def analyze(ctx):
    k = constants(ctx)
    items, controls = [], []
    for song in k["SONGS"]:  # 1. references realised to SMF
        ok, n = realise(ctx, ctx.root / k["SONG_DIR"] / f"{song}.mgl", k["BOOT_SEED"], ctx.out_dir / "refs" / f"{song}.mid")
        items.append({"unit": song, "path": f"refs/{song}.mid", "ok": ok, "calls": {"snapshot": n, "analyze": None}})
    for it in items:  # 2. controls written before any score
        for gen in k["GENERATORS"]:
            for seed in k["SEEDS"]:
                unit = f"{gen}-{it['unit']}-s{seed}"
                c = {"set": gen, "unit": unit, "song": it["unit"], "seed": seed, "path": None, "ok": False,
                     "calls": {"control": None, "analyze": None}}
                if it["ok"]:
                    out = ctx.out_dir / "controls" / f"{unit}.mid"
                    out.parent.mkdir(parents=True, exist_ok=True)
                    ok, c["calls"]["control"] = call(ctx, ["lab", "control", "--kind", k["CONTROL_KIND"][gen], "--like",
                                                           str(ctx.out_dir / it["path"]), "--seed", str(seed),
                                                           "--out", str(out)], keep=False)
                    c["path"], c["ok"] = f"controls/{unit}.mid", ok and out.is_file()
                controls.append(c)
    for c in controls:
        if c["ok"]:
            ctx.keep_song(ctx.out_dir / c["path"], "controls", c["unit"], c["seed"],
                          command="scripts/experiments/e59 " + c["set"])
    cards = call(ctx, ["metrics", "card", "--all"])[1]
    for unit in items + controls:  # 3. every arm through the same import
        score(ctx, unit)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY, "cards_call": cards,
             "context": {"seeds": ctx.seeds, "fallback_active": ctx.fallback_active, "dry_run": ctx.mode != "registered"},
             "items": items, "controls": controls, "recorded": recorded_plans(ctx, len(items) + len(controls))}
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
