"""E56 descriptive re-analysis of the MG-286 recorded arms (MG-811, R6-198): registered analysis, run by run_experiment.py.

Recorded data only, read through the R6-220 corpus loader (corpus.py) with every plan file checked against its cell's
mgl_sha256; zero provider calls. Each accepted plan is realised with its cell seed (`studio snapshot`) and scored by
`studio adherence` against its prompt's stated attributes (R6-220 sidecar): tempo and metre as plan_vs_brief judges
them, the key from the notes-only realised key (corpus.key_met). Prompt-level pass rates per arm, intention to treat
(a cell without an accepted plan scores 0) with per protocol beside it; within-provider pairings described with the
Hodges-Lehmann shift and a percentile bootstrap 95% interval over prompts (no test, no p). A4 is re-derived offline
with the MG-281 A1 refinement (`studio lab critique-loop --mode a1`). Claude and local tables are never pooled.

Outcome (spec FR-007): support when every X8 count stated before the run agrees; contrary when one differs (named);
not_estimable when the recorded sources are absent, a cell is excluded for a crash or timeout, or no plan is accepted.
"""
import json
import shutil
import tempfile
from pathlib import Path

import corpus
import stats

FIELDS = ("tempo", "key", "metre")
PAIRINGS = (("claude-tools", "claude-direct-mgl"), ("local-llm-tools", "local-llm"))
X8_SEED = 2026
X8_ACCEPTED = {"claude-direct-mgl": (28, 2), "claude-tools": (30, 0)}  # (accepted, failed) cells at seed 2026
DEVIATIONS = [
    "E56 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
    "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
    "E56 method note: the entry names `studio reproduce` for re-realisation; it prints the SMF hash but writes no file, "
    "so the scored realisation comes from `studio snapshot` with the same plan and seed (equal SMF sha256).",
    "E56 method note: no `studio lab` mode is called A4; the MG-281 refinement A4 recorded is `studio lab critique-loop "
    "--mode a1` (default budget; the recorded A4 budget is not in the cells).",
]


def verdicts(env, attrs):
    """(realised verdicts, declared verdicts) per stated field: True, False or None (not stated)."""
    res = (env or {}).get("result") or {}
    pvb = res.get("plan_vs_brief") or {}
    real, decl = {}, {}
    for f, side in (("tempo", "tempo"), ("metre", "metre")):
        stated = attrs.get(f) is not None
        real[f] = decl[f] = (pvb.get(side) or {}).get("pass") is True if stated else None
    real["key"] = corpus.key_met((res.get("realised_key") or {}).get("key"), attrs)
    decl["key"] = corpus.key_met(res.get("declared_key"), attrs)
    return real, decl


def passes(v):
    stated = [x for x in v.values() if x is not None]
    return float(bool(stated) and all(stated))


def realise_and_score(ctx, tmp, r, brief):
    plan, out = ctx.root / r["plan_file"], tmp / f"{len(list(tmp.iterdir())):05d}.mid"
    code, env = ctx.studio("release", "midigenesis_ws", ["snapshot", "--input", str(plan), "--seed", str(r["seed"]),
                                                         "--out", str(out), "--overwrite"])
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(r["id"], "timeout" if code is None else f"crash exit {code}")
        return "excluded", None
    if code != 0 or not out.is_file():
        return "refused", None
    code, env = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", str(plan), "--brief", str(brief),
                                                         "--score", str(out)])
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(r["id"], "timeout" if code is None else f"crash exit {code}")
        return "excluded", None
    return ("scored", env) if code == 0 else ("refused", None)


def prompt_means(rows, arm, value):
    by = {}
    for row in rows:
        if row["arm"] == arm and value(row) is not None:
            by.setdefault(row["prompt"], []).append(value(row))
    return {p: stats.mean(v) for p, v in sorted(by.items())}


def rate(means):
    return round(stats.mean(means.values()), 6) if means else None


def pairing(a, b):
    common = sorted(set(a) & set(b))
    if not common:
        return {"prompts": 0, "mean_difference": None, "hodges_lehmann": None}
    d = [a[p] - b[p] for p in common]
    hl = stats.hodges_lehmann(d)
    return {"prompts": len(common), "mean_difference": round(stats.mean(d), 6),
            "hodges_lehmann": {"estimate": hl["estimate"], "interval": hl["interval"], "method": hl["method"],
                               "resamples": hl.get("resamples"), "seed": hl.get("seed"), "zeros": hl["zeros"]}}


def a4_rows(ctx, cells, by_id):
    rows, not_refinable = [], []
    for r in cells:
        d = by_id.get(r["shares_plan_with"] or "")
        if d is None or d["grade"] != "bindable":
            not_refinable.append({"id": r["id"], "reason": "no accepted claude-direct-mgl plan shared"})
            continue
        code, env = ctx.studio("release", "midigenesis_ws", ["lab", "critique-loop", "--song", str(ctx.root / d["plan_file"]),
                                                             "--compile-seed", str(r["seed"]), "--seed", str(r["seed"]),
                                                             "--mode", "a1"])
        ref = (((env or {}).get("result") or {}).get("refinement") or {}) if code == 0 else {}
        crash = code is None or code == 1 or (code != 0 and env is None)
        if crash:
            ctx.exclude(r["id"], "timeout" if code is None else f"crash exit {code}")
        if not ref:
            not_refinable.append({"id": r["id"], "reason": f"critique-loop exit {code}", "crash": crash})
            continue
        rows.append({"id": r["id"], "prompt": r["prompt"], "seed": r["seed"], "initial": ref.get("initial"),
                     "final": ref.get("final"), "improvement": ref.get("improvement"), "accepted": ref.get("accepted")})
    gain = {}
    for row in rows:
        gain.setdefault(row["prompt"], []).append(row["final"] - row["initial"])
    shift = pairing({p: stats.mean(v) for p, v in gain.items()}, {p: 0.0 for p in gain})
    return {"rows": rows, "not_refinable": not_refinable, "final_minus_initial": shift,
            "note": "plan-level A4 adherence equals claude-direct-mgl by construction (shared plan)"}


def analyze(ctx):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return {"outcome": "not_estimable",
                "reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised",
                "coverage": [{"source_path": p, "present": False} for p in missing]}
    records = list(corpus.load(ctx.root).iter_records("cell"))
    by_id = {r["id"]: r for r in records}
    cells = [r for r in records if r["arm"] in corpus.LLM_ARMS]
    attrs = {a["id"]: a for a in json.loads((ctx.root / corpus.TUNING_SIDECAR).read_text(encoding="utf-8"))["prompts"]}
    rows, excluded = [], []
    tmp = Path(tempfile.mkdtemp(prefix="e56-"))
    try:
        for r in cells:
            row = {k: r[k] for k in ("id", "arm", "provider", "label", "prompt", "seed")}
            row.update(status="not_accepted", verdicts=None, declared=None, itt=0.0, pp=None, realised_key=None)
            if r["reason"] == "mgl_sha256_mismatch":
                ctx.exclude(r["id"], "plan file sha256 differs from its cell")
                excluded.append({"id": r["id"], "reason": "mgl_sha256_mismatch", "plan_file": r["plan_file"]})
                row.update(status="excluded", itt=None)
            elif r["grade"] == "bindable":
                a = attrs[r["prompt"]]
                brief = tmp / f"brief-{r['prompt']}.json"
                brief.write_text(json.dumps(corpus.brief_targets(a)), encoding="utf-8")
                st, env = realise_and_score(ctx, tmp, r, brief)
                if st == "excluded":
                    row.update(status="excluded", itt=None)
                    excluded.append({"id": r["id"], "reason": "crash or timeout"})
                elif st == "refused":
                    row.update(status="refused", pp=0.0)
                else:
                    real, decl = verdicts(env, a)
                    row.update(status="accepted", verdicts=real, declared=decl, itt=passes(real), pp=passes(real),
                               realised_key=((env.get("result") or {}).get("realised_key") or {}).get("key"))
            elif r["status"] != "ok":
                row["status"] = "failed"
            rows.append(row)
        a4 = a4_rows(ctx, [r for r in records if r["arm"] == "A4"], by_id)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    arms = {}
    for arm in corpus.LLM_ARMS:
        mine = [x for x in rows if x["arm"] == arm]
        if not mine:
            continue
        acc = [x for x in mine if x["status"] in ("accepted", "refused")]
        arms[arm] = {"provider": mine[0]["provider"], "cells": len(mine), "accepted": len(acc),
                     "accepted_rate": round(len(acc) / len(mine), 6),
                     "itt": rate(prompt_means(rows, arm, lambda x: x["itt"])),
                     "per_protocol": rate(prompt_means(rows, arm, lambda x: x["pp"])),
                     "attributes": {f: {"met": sum(1 for x in acc if (x["verdicts"] or {}).get(f) is True),
                                        "stated": sum(1 for x in acc if x["verdicts"] and x["verdicts"][f] is not None)}
                                    for f in FIELDS}}
    pairings = {}
    for a, b in PAIRINGS:
        if a in arms and b in arms:
            pairings[f"{a} - {b}"] = {
                "provider": arms[a]["provider"],
                "itt": pairing(prompt_means(rows, a, lambda x: x["itt"]), prompt_means(rows, b, lambda x: x["itt"])),
                "per_protocol": pairing(prompt_means(rows, a, lambda x: x["pp"]), prompt_means(rows, b, lambda x: x["pp"]))}
    census = {}
    for r in cells:
        c = census.setdefault(r["arm"], {"matching": 0, "differing": 0, "no_plan": 0})
        c["no_plan" if r["plan_file"] is None else "matching" if r.get("plan_sha256_ok") else "differing"] += 1

    x8 = []
    for arm, (acc, failed) in X8_ACCEPTED.items():
        at = [x for x in rows if x["arm"] == arm and x["seed"] == X8_SEED]
        x8.append({"statement": f"{arm} accepted cells at seed {X8_SEED}", "x8": acc,
                   "observed": sum(1 for x in at if x["status"] in ("accepted", "refused"))})
        x8.append({"statement": f"{arm} failed cells at seed {X8_SEED}", "x8": failed,
                   "observed": sum(1 for x in at if x["status"] == "failed")})
        acc_rows = [x for x in rows if x["arm"] == arm and x["status"] == "accepted"]
        met = sum(1 for x in acc_rows if passes(x["declared"]) == 1.0)
        x8.append({"statement": f"{arm} plans declaring every stated tempo, key and metre (per protocol)",
                   "x8": 1.0, "observed": round(met / len(acc_rows), 6) if acc_rows else None})
    for row in x8:
        row["agrees"] = row["observed"] == row["x8"]
    for name, obj in (("cells.json", rows), ("arms.json", {"arms": arms, "pairings": pairings, "a4": a4,
                                                           "census": census}), ("x8.json", x8)):
        (ctx.out_dir / name).write_text(json.dumps(obj, indent=1, sort_keys=True), encoding="utf-8")

    coverage = [{"id": x["id"], "status": x["status"]} for x in rows]
    secondary = {"accepted_rate": {a: v["accepted_rate"] for a, v in arms.items()}, "arms": arms,
                 "local": pairings.get("local-llm-tools - local-llm"), "a4": a4, "census": census, "x8": x8,
                 "excluded": excluded, "note": "Claude and local tables side by side, never pooled or compared"}
    crashed = [x for x in excluded if x["reason"] == "crash or timeout"] + [n for n in a4["not_refinable"] if n.get("crash")]
    if crashed or not any(x["status"] == "accepted" for x in rows):
        return {"outcome": "not_estimable", "coverage": coverage, "secondary": secondary,
                "reason": f"incomplete census: {len(crashed)} cell(s) excluded for a crash or timeout" if crashed
                else "no accepted plan observed"}
    main = pairings.get("claude-tools - claude-direct-mgl") or {}
    itt = main.get("itt") or {}
    hl = itt.get("hodges_lehmann") or {}
    disagree = [x for x in x8 if not x["agrees"]]
    res = {"outcome": "contrary" if disagree else "support",
           "primary": {"metric": "prompt-level stated-attribute adherence pass rate per arm (R6-007, notes-only key), "
                                 "ITT; paired difference claude-tools minus claude-direct-mgl",
                       "estimate": itt.get("mean_difference"), "interval": hl.get("interval"),
                       "hodges_lehmann": hl.get("estimate"),
                       "itt": {a: arms[a]["itt"] for a in ("claude-tools", "claude-direct-mgl") if a in arms},
                       "per_protocol": {"rates": {a: arms[a]["per_protocol"] for a in ("claude-tools", "claude-direct-mgl")
                                                  if a in arms}, "pairing": main.get("per_protocol")},
                       "n_units": itt.get("prompts", 0),
                       "mde": "not_applicable: descriptive reanalysis of X8 units (no test, no p)"},
           "secondary": secondary, "coverage": coverage}
    if disagree:
        res["reason"] = "count(s) differ from X8: " + "; ".join(f"{x['statement']}: X8 {x['x8']}, observed {x['observed']}"
                                                                for x in disagree)
    return res
