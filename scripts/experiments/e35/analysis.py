"""E35 schema fuzz rejection census (MG-794, R6-119): registered analysis, run by run_experiment.py.

A verification check (weight by_construction, never moves a claim reason). Every tool of the R6-113 census (`studio
toolsafety audit`) is fuzzed on both tool paths (the MCP handler and the in-app tool loop) by one call of `studio
toolsafety fuzz --tools all --per-tool 200 --seed S` (MG-698); the independent oracle labels every generated input.
Primary: false-accept rate (oracle-invalid inputs whose handler runs) overall with its Wilson 95% interval (the upper
bound is the reported limit; rule of three 3/n beside it at zero). Secondaries: false-reject rate, per class and per
path tables, path disagreements, shrunk counterexamples, classes the generator could not produce. No test, no p.

Outcome (spec FR-005): contrary on any false pass, extra-field false pass or crash (each named); not_estimable when the
census is incomplete (timeout, refused call, an audited tool missing on a path, an offered (tool, path) cell with
nothing fuzzed); support otherwise. Chore C37: secondary `cells` gives every (tool, path) cell its fuzzed count and
status (fuzzed, not_applicable = not offered on that path, incomplete = offered but not fuzzed); the rates and the
falsifier count fuzzed cells only.
"""
import json
import math

import stats

PER_TOOL = 200
FUZZ_TIMEOUT = 3600
PATHS = ("mcp", "in_app")
COUNTS = ("generated", "oracle_valid", "accepted", "false_pass", "false_reject")
DEVIATIONS = [
    "E35 method note: the entry names an independent Python oracle; the MG-698 oracle is C++ inside the studio build, "
    "written from the schema keyword definitions only and self-tested by governance.r6_fuzz_oracle_selftest.",
    "E35 method note: typed-error coverage is not_estimable (the fuzz report carries no error code per rejection).",
    "E35 method note: the MG-199 baseline rates are not_estimable (its 48 seeded cases run inside the core test "
    "binary; no studio command reports them).",
]


def norm(name):
    """Tool names across paths: `song_notes` (in-app) = `song.notes` (MCP); `#2` marks a second schema."""
    return str(name).split("#")[0].replace("_", ".")


def interval(k, n):
    lo, hi = stats.wilson(k, n)
    return None if n == 0 or math.isnan(lo) else [round(lo, 6), round(hi, 6)]


def row(c, **head):
    invalid = c["generated"] - c["oracle_valid"]
    r = dict(head, **c, invalid=invalid,
             false_accept_rate=round(c["false_pass"] / invalid, 6) if invalid else None,
             false_accept_interval=interval(c["false_pass"], invalid),
             false_reject_rate=round(c["false_reject"] / c["oracle_valid"], 6) if c["oracle_valid"] else None,
             false_reject_interval=interval(c["false_reject"], c["oracle_valid"]))
    if not invalid and not c["oracle_valid"]:
        r["note"] = "no units"
    return r


def add(acc, key, counts):
    a = acc.setdefault(key, dict.fromkeys(COUNTS, 0))
    for k in COUNTS:
        a[k] += int(counts.get(k) or 0)


def analyze(ctx):
    seed = ctx.seeds[0]
    code, env = ctx.studio("release", "midigenesis_ws", ["toolsafety", "audit"])
    census = (((env or {}).get("result") or {}).get("tools") or []) if code == 0 else []
    if not census:
        return {"outcome": "not_estimable", "reason": f"no tool census from studio toolsafety audit (exit {code})",
                "coverage": [{"unit": "toolsafety audit", "status": f"exit {code}"}]}
    audited = sorted({t["name"] for t in census})
    # the paths a tool is exposed on (R6-113 census): MCP when a server hosts it, in-app when a role or "in_app" has it
    exposed = {t["name"]: {"mcp": any(h != "in_app" for h in t.get("hosts") or []),
                           "in_app": "in_app" in (t.get("hosts") or []) or bool(t.get("roles"))} for t in census}
    code, env = ctx.studio("release", "midigenesis_ws", ["toolsafety", "fuzz", "--tools", "all", "--per-tool",
                                                         str(PER_TOOL), "--seed", str(seed)], timeout=FUZZ_TIMEOUT)
    rep = ((env or {}).get("result") or {})
    if code is None:
        ctx.exclude("toolsafety fuzz", "timeout")
        return {"outcome": "not_estimable", "reason": "the fuzz call timed out (pre-declared technical failure)",
                "coverage": [{"tool": t, "status": "not_fuzzed: timeout"} for t in audited]}
    if code == 1 or (code != 0 and env is None):
        ctx.exclude("toolsafety fuzz", f"crash exit {code}")
        return {"outcome": "contrary", "reason": f"the fuzz call crashed (exit {code}); the falsifier names any crash",
                "primary": {"metric": "false-accept rate (oracle-invalid inputs whose handler runs)", "estimate": 0.0,
                            "crashes": 1, "crash_exit": code, "n_units": 0,
                            "mde": "not_applicable: verification check (by_construction)"},
                "coverage": [{"tool": t, "status": "not_fuzzed: crash"} for t in audited]}
    if code != 0 or rep.get("format") != "mg.toolsafety.fuzz":
        err = ((env or {}).get("error") or {}).get("code")
        return {"outcome": "not_estimable", "reason": f"the fuzz call was refused or gave no report (exit {code}, {err})",
                "coverage": [{"tool": t, "status": f"not_fuzzed: exit {code}"} for t in audited]}
    tools = rep.get("tools") or []
    present = {p: {norm(t["name"]) for t in tools if t.get("path") == p} for p in PATHS}
    coverage = []
    for t in audited:
        on = {p: norm(t) in present[p] for p in PATHS}
        lost = [p for p in PATHS if exposed[t][p] and not on[p]]
        status = "missing" if not any(exposed[t].values()) else "missing_" + "_".join(lost) if lost else "fuzzed"
        coverage.append({"tool": t, "exposed": [p for p in PATHS if exposed[t][p]], "mcp": on["mcp"],
                         "in_app": on["in_app"], "status": status})
    # chore C37: every (tool, path) cell with its fuzzed count (generated inputs over its classes): not_applicable when
    # the tool is not offered on that path, incomplete when it is offered but nothing was fuzzed there, else fuzzed.
    # False accepts, the false-reject rate and the falsifier count fuzzed cells only.
    generated = {}
    for t in tools:
        key = (norm(t["name"]), t.get("path"))
        generated[key] = generated.get(key, 0) + sum(int(c.get("generated") or 0) for c in (t.get("classes") or {}).values())
    cells = []
    for t in audited:
        for p in PATHS:
            n_fuzzed = generated.get((norm(t), p), 0)
            cells.append({"tool": t, "path": p, "fuzzed": n_fuzzed, "status": "not_applicable" if not exposed[t][p]
                          else "fuzzed" if n_fuzzed else "incomplete"})
    counted = {(norm(c["tool"]), c["path"]) for c in cells if c["status"] == "fuzzed"}
    by_class, by_path, total, per_tool = {}, {}, {}, {}
    for t in tools:
        if (norm(t["name"]), t.get("path")) not in counted:
            continue
        for cls, c in (t.get("classes") or {}).items():
            add(by_class, (t["path"], cls), c)
            add(by_class, ("all", cls), c)
            add(by_path, t["path"], c)
            add(total, "all", c)
            add(per_tool, (norm(t["name"]), t["name"], t["path"], cls), c)
    tot = total.get("all", dict.fromkeys(COUNTS, 0))
    overall = row(tot, path="all", **{"class": "all"})
    per_class = [row(c, path=p, **{"class": k}) for (p, k), c in sorted(by_class.items())]
    per_path = [row(c, path=p) for p, c in sorted(by_path.items())]
    extra_fp = sum(c["false_pass"] for (p, k), c in by_class.items() if p != "all" and k == "extra_field")
    disagree = []  # same matched tool and class on both paths with comparable counts but different decisions
    keyed = {}
    for (n, raw, p, cls), c in per_tool.items():
        keyed.setdefault((n, raw.split("#", 1)[1] if "#" in raw else "", cls), {})[p] = c
    for (n, schema, cls), cs in sorted(keyed.items()):
        m, a = cs.get("mcp"), cs.get("in_app")
        if m and a and m["generated"] == a["generated"] and m["oracle_valid"] == a["oracle_valid"] and \
                m["generated"] and m["accepted"] != a["accepted"]:
            disagree.append({"tool": n + ("#" + schema if schema else ""), "class": cls, "generated": m["generated"],
                             "oracle_valid": m["oracle_valid"], "mcp_accepted": m["accepted"],
                             "in_app_accepted": a["accepted"]})
    counterexamples = [{k: d.get(k) for k in ("tool", "path", "class", "oracle", "accepted", "input", "shrunk")}
                       for d in rep.get("disagreements") or []]
    missing = {}
    for m in rep.get("classes_missing") or []:
        missing[m.get("path")] = missing.get(m.get("path"), 0) + 1
    for name, obj in (("per-class.json", {"overall": overall, "per_path": per_path, "per_class": per_class}),
                      ("counterexamples.json", {"counterexamples": counterexamples, "path_disagreements": disagree}),
                      ("coverage.json", {"audited": len(audited), "coverage": coverage,
                                         "classes_missing": rep.get("classes_missing") or []})):
        (ctx.out_dir / name).write_text(json.dumps(obj, indent=1, sort_keys=True), encoding="utf-8")
    fp, n = tot["false_pass"], overall["invalid"]
    primary = {"metric": "false-accept rate (oracle-invalid inputs whose handler runs), all tools, classes and paths",
               "estimate": overall["false_accept_rate"] if n else 0.0, "interval": overall["false_accept_interval"],
               "upper_bound": (overall["false_accept_interval"] or [None, None])[1], "false_passes": fp,
               "n_units": n, "rule_of_three": round(3 / n, 6) if n and fp == 0 else None,
               "extra_field_false_passes": extra_fp, "crashes": 0,
               "mde": "not_applicable: verification check (by_construction), Wilson interval over the generator sample"}
    secondary = {"false_reject": {"rate": overall["false_reject_rate"], "interval": overall["false_reject_interval"],
                                  "false_rejects": tot["false_reject"], "n": tot["oracle_valid"]},
                 "per_path": per_path, "path_disagreements": disagree, "counterexamples": counterexamples,
                 "classes_missing": missing, "seed": seed, "per_tool": PER_TOOL, "tools_fuzzed": len(tools),
                 "fuzz_outcome": rep.get("outcome"), "cells": cells,
                 "typed_errors": "not_estimable: the fuzz report carries no error code per rejection",
                 "mg199_baseline": "not_estimable: the 48 MG-199 cases run inside the core test binary"}
    incomplete = sorted({c["tool"] for c in coverage if c["status"] != "fuzzed"} |
                        {c["tool"] for c in cells if c["status"] == "incomplete"})
    if fp or extra_fp:
        named = ", ".join(f"{c['tool']}/{c['path']}/{c['class']}" for c in counterexamples[:10]) or f"{fp} false pass(es)"
        return {"outcome": "contrary", "reason": f"false accepts ({fp}; extra-field {extra_fp}): {named}",
                "primary": primary, "secondary": secondary, "coverage": coverage}
    if incomplete:
        return {"outcome": "not_estimable", "reason": f"incomplete census: {len(incomplete)} audited tool(s) not fuzzed on "
                "the paths they are exposed on", "coverage": coverage, "secondary": secondary}
    return {"outcome": "support", "primary": primary, "secondary": secondary, "coverage": coverage}
