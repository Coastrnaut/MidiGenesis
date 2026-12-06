"""E49 MGL grammar-fuzz census (MG-805, R6-174): registered analysis, run by run_experiment.py (outside ctest).

A census (weight check, no family, no p). Arms through `midigenesis_ws studio mgl fuzz`: (1+2) grammar-coverage
derivations and the campaign's invalid-by-construction mutants (`--mode grammar`), (3) the MG-166 byte mutants
(`--mode bytes`, 20,000 cases spread over the seed documents) and (4) the uniform ablation (`--mode uniform`). A grammar
or uniform call returns fewer cases than requested, so an arm runs successive seeds 20261203, 20261204, ... until the
replies' `cases` add up to 20,000. `studio mgl roundtrip` checks P1..P5 on every seed document.

Primary: bounded-failure rate of arms 1-3 (cases with no crash, timeout or unbounded/unsanitized diagnostics) with the
rule-of-three bound when no case failed. Outcome (spec FR-005): support when crashes, timeouts, rejected grammar
sentences and non-idempotent formats are all zero (and no unbounded diagnostic, the entry's falsifier, and no
unclassified finding); contrary otherwise; not_estimable when
a command is missing or the census is incomplete (an excluded call, an arm short of its count).
"""
import json
from pathlib import Path

import stats

TARGET = 20000
SEED0 = 20261203
MAX_CASES_PER_CALL = 5000
MAX_CALLS = 2000
TIMEOUT = 3600
SONGS = "tests/fixtures/r6/main/songs"   # the 24 R6-004 songs
ROUND5 = "tests/fixtures/round5"         # the stored Round 5 MGL in the repository
CLASS = {"exception": "crash", "timeout": "timeout", "unbounded": "unbounded", "unsanitized": "unbounded",
         "disagreement": "rejected_grammar", "roundtrip": "non_idempotent", "expectation": "expectation",
         "stability": "stability"}
FAILING = ("crash", "timeout", "unbounded", "unclassified")   # a failed case in the primary
PREDICATE = {"crash": "crashes", "timeout": "timeouts", "unbounded": "unbounded_diagnostics",
             "rejected_grammar": "rejected_grammar_sentences",
             "non_idempotent": "non_idempotent_formats", "unclassified": "unclassified_findings"}
UNMEASURED = {
    "expected_code_match_per_class": "the studio CLI lists invalid cases and expectation misses without their class",
    "diagnostic_stability": "`studio mgl fuzz` runs the campaign without the stability pass",
    "p99_time_vs_size": "the studio CLI reports no per-case time or input size",
    "soft_budget_2s": "the 2 s soft budget count is not in the studio CLI output (only the 10 s hard cap)",
    "shrunk_inputs": "the studio CLI campaign does not shrink; findings are listed with arm, seed and case index",
}
DEVIATIONS = [
    "E49 method note: `studio mgl fuzz` takes at most 5000 cases per call and a grammar or uniform call returns fewer "
    "cases than requested; each arm runs successive seeds from 20261203 until the replies' cases add up to 20,000.",
    "E49 method note: the entry asks 2,000 invalid mutants per class over 10 classes; the studio CLI runs the "
    "product's campaign mix and reports only the valid/invalid split, so the invalid count is the campaign's.",
    "E49 method note: the entry's per-case budget is 2 s; the studio CLI reports only the product's 10 s hard cap "
    "(`timeout` findings), so a case between 2 s and 10 s is not seen.",
    "E49 method note: per-class expected-code match, diagnostic stability, the p99 time slope and shrinking are not "
    "reachable through the studio CLI on this build (reported not_estimable).",
]


def seed_documents(root):
    root = Path(root)
    docs = sorted((root / SONGS).glob("*.mgl"))
    if (root / ROUND5).is_dir():
        docs += sorted((root / ROUND5).rglob("*.mgl"))
    return docs


class Census:
    def __init__(self, ctx):
        self.ctx, self.calls, self.findings, self.coverage, self.incomplete = ctx, [], [], [], []

    def fuzz(self, arm, mode, seed, cases, doc=None):
        args = ["mgl", "fuzz", "--mode", mode, "--cases", str(cases), "--seed", str(seed)]
        args += ["--mgl", str(doc)] if doc else []
        code, env = self.ctx.studio("release", "midigenesis_ws", args, timeout=TIMEOUT)
        res = (env or {}).get("result") if code == 0 else None
        name = doc.name if doc else None
        if res is None:
            unit = f"{arm} seed {seed}" + (f" {name}" if name else "")
            if code is None or code == 1 or env is None:
                self.ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
                status = "excluded:timeout" if code is None else f"excluded:exit {code}"
            else:
                status = f"refused:exit {code}"
            self.coverage.append({"arm": arm, "seed": seed, "document": name, "status": status})
            self.incomplete.append(f"{unit}: {status}")
            return None
        self.calls.append({"arm": arm, "seed": seed, "document": name, **{k: v for k, v in res.items()
                                                                           if k != "finding_list"}})
        for f in res.get("finding_list") or []:
            self.findings.append({"arm": arm, "mode": mode, "seed": seed, "document": name, "index": f.get("index"),
                                  "stage": f.get("stage"), "kind": f.get("kind"),
                                  "class": CLASS.get(f.get("kind"), "unclassified")})
        return res

    def successive(self, arm, mode):
        total = k = 0
        while total < TARGET and k < MAX_CALLS:
            res = self.fuzz(arm, mode, SEED0 + k, min(MAX_CASES_PER_CALL, TARGET - total))
            k += 1
            if res is None:
                return
            if not res.get("cases"):
                break
            total += res["cases"]
        if total < TARGET:
            self.incomplete.append(f"{arm}: {total} of {TARGET} cases after {k} calls")

    def bytes_arm(self, docs):
        base, extra = divmod(TARGET, len(docs))
        for i, doc in enumerate(docs):
            left, k = base + (i < extra), 0
            while left > 0:
                n = min(MAX_CASES_PER_CALL, left)
                if self.fuzz("bytes", "bytes", SEED0 + k, n, doc) is None:
                    return
                left, k = left - n, k + 1


def arm_summary(census, arm):
    calls = [x for x in census.calls if x["arm"] == arm]
    out = {"calls": len(calls), "cases": sum(x.get("cases", 0) for x in calls)}
    for key in ("valid", "invalid", "parsed", "compiled", "refused"):
        if any(key in x for x in calls):
            out[key] = sum(x.get(key, 0) for x in calls)
    for key in ("production_coverage", "alternative_coverage"):
        vals = [x[key] for x in calls if isinstance(x.get(key), (int, float))]
        if vals:
            out[key] = {"min": min(vals), "max": max(vals)}
    found = [f for f in census.findings if f["arm"] == arm]
    kinds = {}
    for f in found:
        kinds[f["kind"]] = kinds.get(f["kind"], 0) + 1
    out["findings_by_kind"] = kinds
    out["distinct_findings"] = sorted({f"{f['kind']}@{f['stage']}" for f in found})
    return out


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    missing = [c for c in ("mgl fuzz", "mgl roundtrip") if c not in have]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"midigenesis_ws (release) has no studio {missing[0]}",
                "coverage": [{"arm": "catalog", "status": f"missing {m}"} for m in missing]}
    docs = seed_documents(ctx.root)
    if not docs:
        return {"outcome": "not_estimable", "reason": "no seed documents", "coverage": [{"arm": "seeds",
                                                                                        "status": "none"}]}
    census = Census(ctx)
    census.successive("grammar", "grammar")
    census.bytes_arm(docs)
    census.successive("uniform", "uniform")

    rt = {"documents": 0, "not_loadable": [], "held": {f"P{i}": 0 for i in range(1, 6)},
          "failed": {f"P{i}": 0 for i in range(1, 6)}}
    for doc in docs:
        code, env = ctx.studio("release", "midigenesis_ws", ["mgl", "roundtrip", "--mgl", str(doc)], timeout=600)
        if code == 4:
            rt["not_loadable"].append(doc.name)
            continue
        if code != 0 or not env:
            ctx.exclude(f"roundtrip {doc.name}", "timeout" if code is None else f"exit {code}")
            census.coverage.append({"arm": "roundtrip", "document": doc.name, "status": f"excluded:exit {code}"})
            census.incomplete.append(f"roundtrip {doc.name}: exit {code}")
            continue
        rt["documents"] += 1
        for p in (env.get("result") or {}).get("properties") or []:
            if p.get("outcome") in ("held", "failed"):
                rt[p["outcome"]][p["id"]] += 1
            if p.get("outcome") == "failed":
                census.findings.append({"arm": "roundtrip", "mode": "roundtrip", "seed": None,
                                        "document": ctx.short(str(doc)), "index": None, "stage": "format",
                                        "kind": "roundtrip_property", "property": p["id"], "reason": p.get("reason"),
                                        "class": "non_idempotent"})
    rt["rates"] = {p: (rt["held"][p] / (rt["held"][p] + rt["failed"][p]) if rt["held"][p] + rt["failed"][p] else None)
                   for p in rt["held"]}

    bad = [f for f in census.findings if f["class"] in PREDICATE]
    (ctx.out_dir / "calls.json").write_text(json.dumps(census.calls, indent=1, sort_keys=True), encoding="utf-8")
    (ctx.out_dir / "counterexamples.json").write_text(json.dumps(bad, indent=1, sort_keys=True), encoding="utf-8")
    coverage = census.coverage or [{"arm": a, "status": "observed"} for a in ("grammar", "bytes", "uniform",
                                                                               "roundtrip")]
    if census.incomplete:
        first = census.incomplete[0]
        more = f" (+{len(census.incomplete) - 1} more)" if len(census.incomplete) > 1 else ""
        return {"outcome": "not_estimable", "reason": f"incomplete census: {first}{more}",
                "coverage": coverage + [{"incomplete": x} for x in census.incomplete]}

    arms = {a: arm_summary(census, a) for a in ("grammar", "bytes", "uniform")}
    n = arms["grammar"]["cases"] + arms["bytes"]["cases"]
    failed = {(f["arm"], f["seed"], f["document"], f["index"]) for f in census.findings
              if f["arm"] in ("grammar", "bytes") and f["class"] in FAILING}
    predicate = {v: sum(f["class"] == k for f in census.findings) for k, v in PREDICATE.items()}
    invalid = arms["grammar"].get("invalid", 0) + arms["uniform"].get("invalid", 0)
    misses = sum(f["class"] == "expectation" for f in census.findings)
    bound = stats.rule_of_three(len(failed), n)["upper"] if not failed else None
    secondary = {
        "predicate": predicate, "arms": arms, "roundtrip": rt,
        "expected_code_match": {"invalid": invalid, "misses": misses,
                                "rate": (invalid - misses) / invalid if invalid else None},
        "stability_findings": sum(f["class"] == "stability" for f in census.findings),
        "unmeasured": dict(UNMEASURED), "seed_documents": [ctx.short(str(d)) for d in docs],
    }
    return {"outcome": "contrary" if any(predicate.values()) else "support",
            "primary": {"metric": "bounded-failure rate: share of arm 1-3 cases (grammar campaign and byte baseline) "
                                  "with no crash, timeout or unbounded/unsanitized diagnostics",
                        "estimate": 1.0 - len(failed) / n if n else 0.0, "failures": len(failed), "n_units": n,
                        "rule_of_three_upper": bound,
                        "mde": "not_applicable: census (weight check; counts and a rule-of-three bound, no p)"},
            "secondary": secondary, "coverage": coverage}
