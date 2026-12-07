"""E57 LLM plan plus engines vs the parser-only route (MG-812, R6-221): the step list, run by run_experiment.py.

Round 7 MG-936 moved the analysis to C++ (tools/evidence/entries/e57.cpp). This file makes the studio calls in the old
order and lists them in steps.json: every bindable recorded plan (corpus.py) realised (`studio snapshot`) and read with
`studio adherence`; the six stand-ins (`studio lab arm`) plus adherence at every (prompt, seed) with an LLM cell; random
valid plans per seed (random_plan: input preparation) kept when reproduce, snapshot and adherence succeed. Then
`mg_evidence entry analyze --entry E57`. Constants and deviations: `mg_evidence entry describe --entry E57`.
"""
import json
import os
import random
import shutil
import tempfile
from pathlib import Path

import corpus

EVIDENCE_ENTRY = "E57"  # the runner reads the deviations from `entry describe`


def constants(ctx):
    code, env = ctx.evidence(["entry", "describe", "--entry", EVIDENCE_ENTRY])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry describe --entry {EVIDENCE_ENTRY}: exit {code}")
    return {name: c["value"] for name, c in env["result"]["constants"].items()}


def call(ctx, args):  # one studio call of the release build: (exit code, its MG-909 call number)
    code, _ = ctx.studio("release", "midigenesis_ws", [str(a) for a in args])
    return code, ctx.calls


def snapshot(ctx, plan, seed, out):
    code, n = call(ctx, ["snapshot", "--input", plan, "--seed", seed, "--out", out, "--overwrite"])
    return code == 0 and out.is_file(), n


def adherence(ctx, smf, plan):
    code, n = call(ctx, ["adherence", "--plan", plan, "--score", smf])
    return code == 0, n


def random_plan(rng, harmony, tonics):
    tonic, mode = rng.choice(tonics), rng.choice(sorted(corpus.MODE_STEPS))
    lines = ["MGL 1", f"TEMPO {rng.randint(40, 200)}", f"KEY {tonic}_{mode.upper()}",
             f"METER {rng.randint(2, 7)}/{rng.choice((4, 8))}"]
    lines += [f"SECTION {name} {rng.choice((2, 4, 8))} BARS" for name in "ABCD"[:rng.randint(1, 4)]]
    if harmony and rng.random() < 0.5:
        lines.append(rng.choice(harmony))
    return "\n".join(lines) + "\n"


def random_plans(ctx, k, tmp, neutral):  # per seed: attempts and the adherence call of every kept plan
    prods = json.loads((ctx.root / k["GRAMMAR"]).read_text(encoding="utf-8"))["productions"]
    harmony = [s for p in prods if p["name"] == "harmony" for s in p.get("sentences", [])]
    out = {}
    for seed in k["RANDOM_SEEDS"]:
        rng, kept, attempts = random.Random(f"E57-random-{seed}"), [], 0
        while len(kept) < k["RANDOM_PLANS"] and attempts < k["RANDOM_PLANS"] * k["MAX_ATTEMPTS"]:
            attempts += 1
            plan = tmp / f"random-{seed}-{attempts:04d}.mgl"
            plan.write_text(random_plan(rng, harmony, tuple(k["TONICS"])), encoding="utf-8")
            if call(ctx, ["reproduce", "--mgl", plan, "--seed", seed])[0] != 0:
                continue
            if not snapshot(ctx, plan, seed, plan.with_suffix(".mid"))[0]:
                continue
            ok, n = adherence(ctx, plan.with_suffix(".mid"), neutral)
            if ok:
                kept.append(n)
        out[str(seed)] = {"attempts": attempts, "kept": kept}
    return out


def analyze(ctx):
    k = constants(ctx)
    steps = {"schema": "mg.entry.steps/1", "run_id": ctx.run_id, "entry": EVIDENCE_ENTRY,
             "context": {"root": os.path.relpath(ctx.root, ctx.out_dir), "dry_run": ctx.mode != "registered"}}
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return entry_analyze(ctx, dict(steps, missing=missing))
    cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    steps["attrs"] = json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]
    prompts = {p["id"]: p for p in json.loads((ctx.root / corpus.TUNING_PROMPTS).read_text(encoding="utf-8"))["prompts"]}
    listed, standins, tmp = [], [], Path(tempfile.mkdtemp(prefix="e57-"))
    try:
        neutral = tmp / "neutral.mgl"
        neutral.write_text(k["NEUTRAL"], encoding="utf-8")
        for r in cells:  # 1. LLM arms
            c = {f: r[f] for f in ("id", "arm", "provider", "label", "prompt", "seed", "grade", "status", "reason")}
            c.update(snapshot=None, written=False, adherence=None)
            if r["reason"] != "mgl_sha256_mismatch" and r["grade"] == "bindable":
                smf = tmp / f"{len(listed):05d}.mid"
                ok, c["snapshot"] = snapshot(ctx, ctx.root / r["plan_file"], r["seed"], smf)
                c["written"] = smf.is_file()
                if ok:
                    c["adherence"] = adherence(ctx, smf, ctx.root / r["plan_file"])[1]
            listed.append(c)
        for prompt, seed in sorted({(r["prompt"], r["seed"]) for r in cells}):  # 2. stand-ins
            hints = prompts[prompt].get("hints") or {}
            for arm in k["STAND_INS"]:
                out = tmp / f"{arm}-{prompt}-{seed}.mid"
                args = ["lab", "arm", "--arm", arm, "--prompt", prompts[prompt]["text"], "--prompt-id", prompt,
                        "--seed", seed, "--out", out, "--overwrite"]
                if arm != "P-text":
                    args += ["--tempo-hint", str(hints["tempo"])] * ("tempo" in hints) + \
                            ["--genre-hint", str(hints["genre"])] * ("genre" in hints)
                code, n = call(ctx, args)
                standins.append({"prompt": prompt, "seed": seed, "arm": arm, "arm_call": n,
                                 "adherence": adherence(ctx, out, neutral)[1] if code == 0 else None})
        steps["random"] = random_plans(ctx, k, tmp, neutral)  # 3. random valid plans
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return entry_analyze(ctx, dict(steps, cells=listed, standins=standins))


def entry_analyze(ctx, steps):
    (ctx.out_dir / "steps.json").write_text(json.dumps(steps, indent=1, sort_keys=True), encoding="utf-8")
    code, env = ctx.evidence(["entry", "analyze", "--entry", EVIDENCE_ENTRY, "--run", str(ctx.out_dir),
                              "--mode", ctx.mode])
    if code != 0:
        raise RuntimeError(f"mg_evidence entry analyze --entry {EVIDENCE_ENTRY}: exit {code} {env}")
    return env["result"]["result"]
