"""E09 seed variance of metrics and composite (MG-780, R6-050): registered analysis, run by run_experiment.py.

A check on a frozen set: the 24 R6-004 plans, each realised with the same 20 seeds (20261203 + k, k = 0..19). Per seed,
one `studio lab rank --ranker composite --compile-seed S` call on a pool of the 24 plans gives the composite score of
every plan (MG-720); per plan and seed, `studio metrics --seeds S` gives every registered metric (null when unknown).
Primary: ICC(1) of the composite (brief = group) with a brief-cluster bootstrap 95% interval (stats.icc1). Secondaries:
per-metric ICC and seed SD (point estimates, per-metric.json), the seed-insensitive briefs, and a labelled sensitivity
without main-03 and main-15 (main-02/main-03 and main-13/main-15 are related by construction, research deviation log
2f4ad7b85). Support predicate composite_icc >= 0.5; no p (check).
"""
import json
import math
import shutil

import stats

BRIEFS = [f"main-{n:02d}" for n in range(1, 25)]
SEEDS = [20261203 + k for k in range(20)]
SONGS = "tests/fixtures/r6/main/songs"
RELATED_DROP = ("main-03", "main-15")  # one song of each related-by-construction pair, for the sensitivity only
THRESHOLD = 0.5


def discover(catalog):
    ids = {c.get("id") for c in (catalog or {}).get("result", {}).get("commands", [])}
    return [c for c in ("lab rank", "metrics") if c not in ids]


def num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) and math.isfinite(x) else None


def failed(ctx, unit, code):
    ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
    return "excluded:timeout" if code is None else f"excluded:exit {code}"


def composite_row(ctx, pool, seed):
    """{brief: score or None} for one seed, or the status string of a failed call."""
    code, env = ctx.studio("release", "midigenesis_ws", ["lab", "rank", "--pool", str(pool), "--ranker", "composite",
                                                         "--compile-seed", str(seed)])
    if code is None or env is None or code != 0:
        return failed(ctx, f"lab rank|{seed}", code), None
    res = env.get("result") or {}
    scores = {str(o.get("id", "")).removesuffix(".mgl"): num(o.get("score"))
              for o in (res.get("ranking") or {}).get("order", [])}
    return scores, res.get("objectives")


def icc_row(groups, resamples=stats.BOOTSTRAP_RESAMPLES):
    row = stats.icc1(groups, resamples=resamples, seed=stats.BOOTSTRAP_SEED)
    est = num(row.get("estimate"))
    return est, row


def per_metric(values):
    """values: {brief: {seed: {id: value}}} -> rows sorted by metric id (point estimates, no interval)."""
    ids = sorted({m for b in values.values() for s in b.values() for m in s})
    rows = []
    for mid in ids:
        groups = [[v for v in (num(values[b][s].get(mid)) for s in values[b]) if v is not None] for b in values]
        known = sum(len(g) for g in groups)
        groups = [g for g in groups if len(g) >= 2]
        row = {"id": mid, "known": known, "briefs_used": len(groups), "icc": None, "seed_sd": None}
        if len(groups) < 2:
            row["reason"] = "fewer than 2 briefs with at least 2 known values"
        else:
            n, k = sum(len(g) for g in groups), len(groups)
            msw = sum((x - sum(g) / len(g)) ** 2 for g in groups for x in g) / (n - k)
            row["seed_sd"] = round(math.sqrt(msw), 9)
            est, _ = icc_row(groups, resamples=1)
            if est is None:
                row["reason"] = "no variance (all known values equal)"
            else:
                row["icc"] = round(est, 9)
        rows.append(row)
    return rows


def analyze(ctx):
    code, catalog = ctx.studio("release", "midigenesis_ws", ["--help"])
    missing = discover(catalog)
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"no studio {', '.join(missing)} in this build",
                "coverage": [{"unit": "24 briefs x 20 seeds", "status": "no_" + missing[0].replace(" ", "_")}]}
    pool = ctx.out_dir / "pool"
    pool.mkdir(parents=True, exist_ok=True)
    for b in BRIEFS:
        shutil.copyfile(ctx.root / SONGS / f"{b}.mgl", pool / f"{b}.mgl")
    composite, objectives, coverage = {b: {} for b in BRIEFS}, None, []
    values = {b: {} for b in BRIEFS}
    for seed in SEEDS:
        scores, obj = composite_row(ctx, pool, seed)
        objectives = objectives or obj
        for b in BRIEFS:
            status = scores if isinstance(scores, str) else ("observed" if scores.get(b) is not None else "no_score")
            if status == "observed":
                composite[b][seed] = scores[b]
            code, env = ctx.studio("release", "midigenesis_ws", ["metrics", "--input", str(ctx.root / SONGS / f"{b}.mgl"),
                                                                 "--seeds", str(seed)])
            if code is None or env is None or code != 0:
                failed(ctx, f"metrics|{b}|{seed}", code)
            else:
                values[b][seed] = (env.get("result") or {}).get("values") or {}
            coverage.append({"brief": b, "seed": seed, "status": status})
    rows = per_metric({b: v for b, v in values.items() if v})
    defined = [r for r in rows if r["icc"] is not None]
    pm = {"seeds": SEEDS, "briefs": BRIEFS, "interpretation": "diagnostic, not quality; point estimates",
          "metrics": rows}
    (ctx.out_dir / "per-metric.json").write_text(json.dumps(pm, indent=1, sort_keys=True), encoding="utf-8")
    insensitive = [b for b in BRIEFS if len(set(composite[b].values())) == 1 and len(composite[b]) == len(SEEDS)]
    secondary = {"objectives": objectives, "metrics_reported": len(rows), "metrics_icc_defined": len(defined),
                 "metrics_icc_ge_0_5": sum(1 for r in defined if r["icc"] >= THRESHOLD),
                 "metrics_known_below_480": sum(1 for r in rows if r["known"] < len(BRIEFS) * len(SEEDS)),
                 "seed_insensitive_briefs": {"count": len(insensitive), "briefs": insensitive}}
    unobserved = [c for c in coverage if c["status"] != "observed"]
    if unobserved:
        return {"outcome": "not_estimable", "reason": f"{len(unobserved)} of {len(coverage)} composite cells not observed",
                "coverage": coverage, "secondary": secondary}
    est, row = icc_row([[composite[b][s] for s in SEEDS] for b in BRIEFS])
    if est is None:
        return {"outcome": "not_estimable", "reason": f"composite ICC undefined: {row.get('reason') or 'no variance'}",
                "coverage": coverage, "secondary": secondary}
    kept = [b for b in BRIEFS if b not in RELATED_DROP]
    s_est, s_row = icc_row([[composite[b][s] for s in SEEDS] for b in kept])
    secondary["related_pair_sensitivity"] = {
        "label": "sensitivity: composite ICC without main-03 and main-15 (related by construction to main-02 and main-13)",
        "estimate": s_est, "interval": list(s_row.get("interval") or []), "n_briefs": len(kept)}
    res = {"outcome": "support" if est >= THRESHOLD else "contrary",
           "primary": {"metric": "ICC(1) of the composite (between-brief share of variance)", "estimate": est,
                       "interval": list(row["interval"]), "method": row.get("method"), "n_briefs": len(BRIEFS),
                       "n_seeds": len(SEEDS), "seeds": SEEDS, "support_predicate": f"composite_icc >= {THRESHOLD}",
                       "mde": "not_applicable: check on a frozen set (no test, no p)"},
           "secondary": secondary}
    if est < THRESHOLD:
        res["reason"] = f"composite ICC {est:.3f} < {THRESHOLD}: seed noise dominates brief differences"
    if insensitive:
        res.setdefault("notes", []).append(f"{len(insensitive)} of 24 briefs have a seed-insensitive composite; a high "
                                           "ICC follows partly from engine construction")
    return res
