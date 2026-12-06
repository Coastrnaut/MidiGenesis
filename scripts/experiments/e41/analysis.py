"""E41 metamorphic census of metrics, engines and analyzers (MG-798, R6-143): registered analysis, run by
run_experiment.py (outside ctest).

Weight check (no family, no p). `midigenesis_ws studio validity metamorphic` checks every registered metric under
every declared relation on 1,000 generated cases (seed 20261203); `--component canary` is the negative control (a
pitch-order metric declared invariant under transposition, which must be flagged). The engine, analyzer and export
verdicts come from the MG-715 suites' recorded tables, which CTest keeps equal to the computed tables.

Primary: count and share of declared (invariant or equivariant) metric-relation pairs that hold; a pair holds when it
has no violation and at least one passed case. Outcome: support (check passes) with no violation anywhere and the
canary flagged; contrary with any violation; not_estimable when the command is missing, a call is excluded, a metric
was skipped, or the canary was not flagged (the harness then cannot detect violations).
"""
import hashlib
import json

import stats

CASES = 1000
SEED = 20261203
TIMEOUT = 3600
DECLARED = ("invariant", "equivariant")
SUITES = {s: f"tests/r6/metamorphic/{s}/verdicts.json" for s in ("engines", "analyzers", "export")}
DEVIATIONS = [
    "E41 method note: `studio validity metamorphic` takes no song and checks generated cases only, so the entry's song "
    "arm (24 R6-004 songs x 3 seeds) is not run; the census is 1,000 generated cases per metric-relation pair.",
    "E41 method note: engine, analyzer and export verdicts are the MG-715 suites' recorded tables (kept equal to the "
    "computed tables by CTest on the same commit), not a studio command run by this entry.",
    "E41 method note: the command has no identity relation; the identity baseline is the identity cases inside each "
    "run, and the negative control is the product's harness canary rather than a random pitch remap.",
    "E41 method note: the command also checks velocity scaling, which the entry does not list; its declared pairs enter "
    "the census like the others.",
]


def state(run):
    if run.get("kind") not in DECLARED:
        return "outside"
    if run.get("violations"):
        return "violated"
    return "held" if run.get("passed") else "unchecked"


def census_call(ctx, args, unit):
    code, env = ctx.studio("release", "midigenesis_ws", args, timeout=TIMEOUT)
    res = (env or {}).get("result") if code == 0 else None
    if res is None:
        if code is None or code == 1 or env is None:
            ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
        return None, f"{unit}: exit {code}"
    return res, None


def components(root):
    out, bad = {}, []
    for suite, rel in SUITES.items():
        path = root / rel
        if not path.is_file():
            out[suite] = {"status": "missing", "path": rel}
            continue
        data = path.read_bytes()
        rows = json.loads(data.decode("utf-8")).get("verdicts") or []
        counts = {}
        for r in rows:
            counts[r.get("verdict")] = counts.get(r.get("verdict"), 0) + 1
        fails = [{k: r.get(k) for k in ("component", "relation", "cases", "applied")} for r in rows
                 if r.get("verdict") == "fails"]
        bad += [{"suite": suite, **f} for f in fails]
        out[suite] = {"path": rel, "sha256": hashlib.sha256(data).hexdigest(), "verdicts": counts, "fails": fails}
    return out, bad


def tally(rows, key):
    out = {}
    for r in rows:
        d = out.setdefault(key(r), {"held": 0, "violated": 0, "unchecked": 0, "outside": 0})
        d[r["state"]] += 1
    return out


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    if "validity metamorphic" not in have:
        ctx.check("catalog", "missing", "validity metamorphic")
        return {"outcome": "not_estimable", "reason": "midigenesis_ws (release) has no studio validity metamorphic",
                "coverage": [{"arm": "catalog", "status": "missing validity metamorphic"}]}
    cex = ctx.out_dir / "counterexamples"
    cex.mkdir(parents=True, exist_ok=True)
    base = ["validity", "metamorphic", "--seed", str(SEED)]
    metric, err1 = census_call(ctx, base + ["--cases", str(CASES), "--out", str(cex), "--overwrite"], "metric census")
    canary, err2 = census_call(ctx, base + ["--component", "canary"], "canary")
    incomplete = [e for e in (err1, err2) if e]
    if metric is not None and metric.get("skipped"):
        incomplete.append(f"metric census skipped {len(metric['skipped'])} metric(s): {metric['skipped'][:3]}")
    flagged = bool(canary and (canary.get("totals") or {}).get("violation_pairs"))
    if canary is not None and not flagged:
        incomplete.append("negative control not flagged: the canary showed no violation (the run is void)")
    coverage = [{"arm": "metric census", "status": metric.get("outcome") if metric else "missing"},
                {"arm": "canary", "status": "flagged" if flagged else "not flagged"}]
    if incomplete:
        more = f" (+{len(incomplete) - 1} more)" if len(incomplete) > 1 else ""
        return {"outcome": "not_estimable", "reason": f"incomplete census: {incomplete[0]}{more}",
                "coverage": coverage + [{"incomplete": x} for x in incomplete]}

    rows, inapplicable, violations, identity = [], {}, [], {}
    for run in metric.get("runs") or []:
        st = state(run)
        rel = run.get("relation")
        rows.append({k: run.get(k) for k in ("metric", "relation", "kind", "cases", "applied", "passed", "violations",
                                             "unknown", "not_checkable", "inapplicable", "identity")} | {"state": st})
        for reason, n in (run.get("inapplicable") or {}).items():
            inapplicable[reason] = inapplicable.get(reason, 0) + n
        identity[rel] = identity.get(rel, 0) + (run.get("identity") or 0)
        if st == "violated":
            ce = run.get("counterexample") or {}
            violations.append({"metric": run.get("metric"), "relation": rel, "case_seed": ce.get("case_seed"),
                               "notes": ce.get("notes"), "original_notes": ce.get("original_notes"),
                               "files": [ctx.short(f) for f in run.get("counterexample_files") or []]})
    (ctx.out_dir / "pairs.json").write_text(json.dumps(rows, indent=1, sort_keys=True), encoding="utf-8")
    comp, comp_bad = components(ctx.root)
    declared = [r for r in rows if r["state"] != "outside"]
    held = [r for r in declared if r["state"] == "held"]
    bounds = [stats.rule_of_three(0, r["passed"])["upper"] for r in held]
    outside = {}
    for r in rows:
        if r["state"] == "outside":
            outside[r["kind"]] = outside.get(r["kind"], 0) + 1
    man = metric.get("manifest") or {}
    secondary = {
        "by_relation": tally(rows, lambda r: r["relation"]),
        "by_family": tally(rows, lambda r: (r["metric"] or "").split(".")[0]),
        "inapplicable": inapplicable, "identity_cases": identity, "violations": violations,
        "canary": {"flagged": flagged, "pairs": (canary.get("totals") or {}).get("violation_pairs")},
        "components": comp, "component_fails": comp_bad,
        "declarations_sha256": man.get("relation_declarations_sha256"),
        "registry_size": man.get("metric_registry_size"), "product_outcome": metric.get("outcome"),
        "outside_primary": outside, "cases": metric.get("cases"), "seed": metric.get("seed"),
    }
    bad = bool(violations or comp_bad)
    return {"outcome": "contrary" if bad else "support",
            "primary": {"metric": "share of declared (invariant or equivariant) metric-relation pairs that hold on "
                                  "every generated case",
                        "estimate": len(held) / len(declared) if declared else 0.0, "held": len(held),
                        "declared": len(declared), "violated": len(violations),
                        "unchecked": sum(r["state"] == "unchecked" for r in declared),
                        "component_fails": len(comp_bad),
                        "detectable_rate_max": max(bounds) if bounds else None,
                        "detectable_rate_nominal": stats.rule_of_three(0, CASES)["upper"],
                        "mde": "not_applicable: check (counts and a rule-of-three detectable rate, no interval, no p)"},
            "secondary": secondary, "coverage": coverage}
