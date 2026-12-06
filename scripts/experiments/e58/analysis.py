"""E58 recorded-plan re-analysis (MG-813, R6-222): registered analysis, run by run_experiment.py.

A descriptive re-analysis of the frozen recorded set, read only through the R6-220 corpus loader (corpus.py) with every
plan file checked against its cell's mgl_sha256. Claude and local cells are never pooled or compared. Parts: (1) each
accepted plan realised with its cell seed (`studio snapshot --input PLAN --seed S --out F.mid`) and its SMF sha256
compared with the recorded midi_sha256; every mismatch classified by the causes frozen in E58 ((a) CADENCE, (b) ENERGY
or DENSITY; (c) export version-1 re-encoding and (d) engine-version change are not testable on this path); (2) grammar
keyword use per arm; (3) repair funnel per arm over all cells; (4) five engine seeds per plan scored with `studio
metrics` (R6-005) and `studio adherence` (R6-007), variance split into prompt, plan residual and engine-seed shares.
Counts, proportions and point values only: no test, no interval, no p.

Outcome (spec FR-008): not_estimable when the recorded sources are absent or a plan's realisation is not observed;
contrary on any unexplained mismatch (named by plan); support otherwise.
"""
import hashlib
import json
import re
import shutil
import tempfile
from pathlib import Path

import corpus

GRAMMAR = "docs/mgl/grammar/mgl-1.grammar.json"
N_SEEDS = 5
CAUSES = {"a": ("CADENCE",), "b": ("ENERGY", "DENSITY")}
NOT_TESTABLE = {
    "c": "export version-1 re-encoding: no studio command re-encodes an SMF as version 1 on this build",
    "d": "engine-version change: the loader's records carry no recorded engine version to compare",
}
DEVIATIONS = [
    "E58 method note: causes (c) export version-1 re-encoding and (d) engine-version change cannot be tested through "
    "the studio CLI and the R6-220 loader on this build; they are reported not_estimable, so 'unexplained' means a "
    "mismatch whose plan uses none of the constructs of causes (a) and (b).",
    "E58 method note: the loader keeps the recorded midi_sha256 only (no recorded SMF), so the first differing event of "
    "a drift row is not_estimable.",
    "E58 method note: the entry cites the loader at scripts/r6/corpus/loader.py; the same R6-220 loader now lives at "
    "scripts/experiments/corpus.py (folder renamed 2026-12-05).",
]


def words(text):
    return set(re.findall(r"\b[A-Z_]+\b", re.sub(r'"[^"]*"', " ", text)))


def realise(ctx, tmp, plan, seed, key):
    out = tmp / f"{len(list(tmp.iterdir())):05d}.mid"
    code, env = ctx.studio("release", "midigenesis_ws", ["snapshot", "--input", str(plan), "--seed", str(seed),
                                                         "--out", str(out), "--overwrite"])
    if code is None or code == 1 or (code != 0 and env is None):
        ctx.exclude(key, "timeout" if code is None else f"crash exit {code}")
        return ("excluded:timeout" if code is None else f"excluded:exit {code}"), None
    if code != 0 or not out.is_file():
        return f"refused:exit {code}", None
    return "observed", out


def adherence_share(env):
    fields = [v for v in (((env or {}).get("result") or {}).get("score_vs_plan") or {}).values()
              if isinstance(v, dict) and v.get("pass") is not None]
    return sum(1 for v in fields if v["pass"]) / len(fields) if fields else None


def pvar(v):
    m = sum(v) / len(v)
    return sum((x - m) ** 2 for x in v) / len(v)


def variance_split(rows):
    """rows: (prompt, plan, [values per seed]) -> shares of total variance (population variances)."""
    rows = [(p, q, v) for p, q, v in rows if v and None not in v]
    allv = [x for _, _, v in rows for x in v]
    if len(rows) < 2 or len(allv) < 2:
        return {"status": "not_estimable", "reason": "fewer than two plans with values", "plans": len(rows)}
    total = pvar(allv)
    seed = sum(pvar(v) * len(v) for _, _, v in rows) / len(allv)
    by_prompt = {}
    for p, q, v in rows:
        by_prompt.setdefault(p, []).extend(v)
    grand = sum(allv) / len(allv)
    prompt = sum(len(v) * (sum(v) / len(v) - grand) ** 2 for v in by_prompt.values()) / len(allv)
    residual = total - seed - prompt
    share = (lambda x: round(x / total, 6)) if total > 0 else (lambda x: None)
    return {"total": round(total, 9), "prompt_share": share(prompt), "plan_residual_share": share(residual),
            "seed_share": share(seed), "plans": len(rows), "prompts": len(by_prompt),
            "llm_sample": "not_estimable: one recorded sample per cell, confounded with the recorded seed"}


def analyze(ctx):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        return {"outcome": "not_estimable",
                "reason": f"recorded sources absent from this checkout ({len(missing)}); no cell is synthesised",
                "coverage": [{"source_path": p, "present": False} for p in missing]}
    cells = [r for r in corpus.load(ctx.root).iter_records("cell") if r["arm"] in corpus.LLM_ARMS]
    accepted = [r for r in cells if r["grade"] == "bindable"]
    excluded = [{"id": r["id"], "reason": r["reason"], "plan_file": r["plan_file"]} for r in cells
                if r["reason"] == "mgl_sha256_mismatch"]
    for x in excluded:
        ctx.exclude(x["id"], "plan file sha256 differs from its cell")
    keywords = json.loads((ctx.root / GRAMMAR).read_text(encoding="utf-8"))["keywords"]
    seeds = list(ctx.seeds[:N_SEEDS])
    drift, coverage, constructs, values = [], [], {}, {}
    tmp = Path(tempfile.mkdtemp(prefix="e58-"))
    try:
        for r in accepted:
            plan = ctx.root / r["plan_file"]
            used = words(plan.read_text(encoding="utf-8"))
            arm = constructs.setdefault(r["arm"], {"provider": r["provider"], "plans": 0, "keywords": {}})
            arm["plans"] += 1
            for k in keywords:
                arm["keywords"][k] = arm["keywords"].get(k, 0) + (k in used)
            status, smf = realise(ctx, tmp, plan, r["seed"], r["id"])
            coverage.append({"id": r["id"], "label": r["label"], "status": status})
            if smf is not None:
                got = hashlib.sha256(smf.read_bytes()).hexdigest()
                if got != r["midi_sha256"]:
                    causes = [c for c, kws in CAUSES.items() if used & set(kws)]
                    drift.append({"id": r["id"], "arm": r["arm"], "provider": r["provider"], "label": r["label"],
                                  "recorded_sha256": r["midi_sha256"], "realised_sha256": got, "causes": causes,
                                  "unexplained": not causes,
                                  "first_difference": "not_estimable: the loader keeps the recorded hash only"})
            for s in seeds:  # part 4
                code, env = ctx.studio("release", "midigenesis_ws", ["metrics", "--mgl", str(plan), "--seeds", str(s)])
                vals = dict((((env or {}).get("result") or {}).get("values") or {}) if code == 0 else {})
                st, out = realise(ctx, tmp, plan, s, f"{r['id']}|seed {s}")
                if out is not None:
                    code, env = ctx.studio("release", "midigenesis_ws", ["adherence", "--plan", str(plan),
                                                                         "--score", str(out)])
                    vals["adherence.pass_share"] = adherence_share(env) if code == 0 else None
                values.setdefault(r["id"], []).append(vals)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    funnel = {}
    for r in cells:  # part 3: every cell, failed ones included
        f = funnel.setdefault(r["arm"], {"provider": r["provider"], "cells": 0, "requests": 0, "repairs": 0,
                                         "status": {}, "accepted": 0})
        f["cells"] += 1
        f["requests"] += r["requests"] or 0
        f["repairs"] += r["repairs"] or 0
        f["status"][str(r["status"])] = f["status"].get(str(r["status"]), 0) + 1
        f["accepted"] += r["grade"] == "bindable"
    for f in funnel.values():
        f["repairs_per_cell"] = round(f["repairs"] / f["cells"], 6) if f["cells"] else None
    for a in constructs.values():
        a["never_used"] = sorted(k for k, n in a["keywords"].items() if n == 0)
    variance = {}
    by_id = {r["id"]: r for r in accepted}
    for prov in sorted({r["provider"] for r in accepted}):  # never pooled across providers
        ids = [i for i in values if by_id[i]["provider"] == prov]
        metrics = sorted({m for i in ids for v in values[i] for m in v})
        variance[prov] = {m: variance_split([(by_id[i]["prompt"], i, [v.get(m) for v in values[i]]) for i in ids])
                          for m in metrics}
    by_cause = {c: sum(c in d["causes"] for d in drift) for c in CAUSES}
    unexplained = [d for d in drift if d["unexplained"]]
    for name, obj in (("drift-causes.json", {"drift": drift, "by_cause": by_cause, "not_testable": NOT_TESTABLE,
                                             "excluded": excluded}),
                      ("constructs.json", constructs), ("funnel.json", funnel), ("variance.json", variance)):
        (ctx.out_dir / name).write_text(json.dumps(obj, indent=1, sort_keys=True), encoding="utf-8")
    secondary = {"mismatches": len(drift), "by_cause": by_cause, "not_testable": NOT_TESTABLE, "drift": drift,
                 "excluded": excluded, "constructs": constructs, "funnel": funnel,
                 "variance_metrics": {p: len(v) for p, v in variance.items()}, "seeds": seeds,
                 "note": "Claude and local tables side by side, never pooled or compared"}
    bad = [c for c in coverage if c["status"] != "observed"]
    if bad:
        return {"outcome": "not_estimable", "reason": f"incomplete census: {len(bad)} plan(s) not realised",
                "coverage": coverage, "secondary": secondary}
    res = {"outcome": "contrary" if unexplained else "support",
           "primary": {"metric": "unexplained mismatches (accepted plans whose evidence-build SMF differs from the "
                                 "recorded midi_sha256 for no listed cause)", "estimate": len(unexplained),
                       "mismatches": len(drift), "by_cause": by_cause, "n_units": len(accepted),
                       "mde": "not_applicable: descriptive census of a frozen recorded set (no interval, no p)"},
           "secondary": secondary, "coverage": coverage}
    if unexplained:
        res["reason"] = "unexplained mismatch(es): " + ", ".join(d["id"] for d in unexplained[:10])
    return res
