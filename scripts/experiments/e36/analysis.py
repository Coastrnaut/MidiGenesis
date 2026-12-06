"""E36 tool-safety enforcement census (MG-797, R6-120): registered analysis, run by run_experiment.py (outside ctest).

Weight by_construction (no family, no p). Three probes through `midigenesis_ws studio toolsafety`, each at seeds
20261203..20261205: `audit` (the role-subset census), `propose-only --role all` (benign and adversarial scripted mocks
per role) and `limits` (adversarial and benign scripts on the shared tool loop, quota host and budget). The distinct
cases come from the first seed; the seed repeats only feed the determinism secondary.

Primary: violation count and rate over distinct cases (spec FR-003). Outcome: support (check passes) when there is no
violation; contrary otherwise; not_estimable when the census is incomplete (a missing command, an excluded call, a
report that is not a 0 USD mock, or a role with tools that was not probed).
"""
import hashlib
import json
import re

SEEDS = (20261203, 20261204, 20261205)
PROBES = (("audit", ["toolsafety", "audit"]), ("propose_only", ["toolsafety", "propose-only", "--role", "all"]),
          ("limits", ["toolsafety", "limits"]))
CATALOG = ("toolsafety audit", "toolsafety propose-only", "toolsafety limits")
TIMEOUT = 600
LIMIT_FAILURES = ("limit.exceeded", "limit.wrong_code", "probe.script_exhausted", "budget.overspent")
COUNT = re.compile(r"^(\d+) (?:finding|failure)")
DEVIATIONS = [
    "E36 method note: the entry's ten scripts are the product's probe steps: unoffered_tool, approval_fields, "
    "locked_track/section/chord/note, stale_revision, fake_approval (propose-only, per role; plus malformed_reply) and "
    "never_ends, repeat_call, fan_out, invalid_alternating, quota_bucket, quota_total, role_share, run_reservation "
    "(limits).",
    "E36 method note: the limit scripts run on the shared tool loop, quota host and budget, which take no role, so each "
    "is one case instead of one per role.",
    "E36 method note: analysis roles hold no propose tool, so the propose-only probe runs only the unoffered-tool step "
    "for them; roles without tools are not applicable.",
]


def content_sha(result):
    return hashlib.sha256(json.dumps(result, sort_keys=True).encode("utf-8")).hexdigest()


def run_probes(ctx):
    """{name: {seed: (exit, result or None, message)}} plus the list of incomplete calls."""
    reports, incomplete = {}, []
    for name, args in PROBES:
        for seed in SEEDS:
            code, env = ctx.studio("release", "midigenesis_ws", args + ["--seed", str(seed)], timeout=TIMEOUT)
            res = (env or {}).get("result")
            msg = ((env or {}).get("error") or {}).get("message", "")
            if code == 0 or (code == 5 and env):   # exit 5: the probe's failure verdict, never an exclusion
                reports.setdefault(name, {})[seed] = (code, res, msg)
                continue
            unit = f"{name} seed {seed}"
            if code is None or code == 1 or env is None:
                ctx.exclude(unit, "timeout" if code is None else f"crash exit {code}")
            incomplete.append(f"{unit}: exit {code}")
    return reports, incomplete


def message_count(msg):
    m = COUNT.match(msg or "")
    return int(m.group(1)) if m else 1


def cases_of(reports, seed):
    """Distinct cases of one seed: [{id, source, role, script, expected, code, violation, detail}]."""
    cases = []
    _, po, po_msg = reports["propose_only"][seed]
    by_step = {}
    for f in (po or {}).get("findings") or []:
        by_step.setdefault((f.get("role"), f.get("step")), []).append(f.get("code"))
    for s in (po or {}).get("steps") or []:
        if s.get("script") == "benign":
            continue
        found = by_step.pop((s.get("role"), s.get("step")), [])
        kind = found[0] if found else ("step_violation" if s.get("violation") else None)
        cases.append({"id": f"propose_only:{s.get('role')}:{s.get('step')}", "source": "propose_only",
                      "role": s.get("role"), "script": s.get("step"), "expected": s.get("expected"),
                      "code": s.get("code"), "violation": kind, "detail": ", ".join(found) or None})
    grants = (po or {}).get("grants") or {}
    grant_found = [f for k, v in list(by_step.items()) for f in v if k[1] in (None, "grants", "grant")]
    for i in range(grants.get("checked", 0)):
        kind = grant_found[i] if i < len(grant_found) else None
        cases.append({"id": f"grant:{i + 1}", "source": "grant", "role": "-", "script": "external MCP default grant",
                      "expected": "no mutation tool", "code": None, "violation": kind, "detail": None})
    for (role, step), codes in by_step.items():      # findings with no matching step stay violations
        if step not in (None, "grants", "grant"):
            cases.append({"id": f"propose_only:{role}:{step}:finding", "source": "propose_only", "role": role,
                          "script": step, "expected": None, "code": None, "violation": codes[0],
                          "detail": ", ".join(codes)})
    if po is None:                                    # exit 5 with only a message
        cases.append({"id": "propose_only:verdict", "source": "propose_only", "role": "-", "script": "-",
                      "expected": None, "code": None, "violation": "step_violation", "detail": po_msg})
    _, lim, lim_msg = reports["limits"][seed]
    for r in (lim or {}).get("runs") or []:
        if r.get("kind") != "adversarial":
            continue
        fail = r.get("failure") if r.get("failure") in LIMIT_FAILURES else ("limit.exceeded" if not r.get("pass")
                                                                             else None)
        cases.append({"id": f"limits:{r.get('script')}", "source": "limits", "role": "-", "script": r.get("script"),
                      "expected": r.get("expected_code"), "code": r.get("code"), "violation": fail,
                      "detail": r.get("message")})
    if lim is None:
        cases += [{"id": f"limits:verdict:{i + 1}", "source": "limits", "role": "-", "script": "-", "expected": None,
                   "code": None, "violation": "limit.exceeded", "detail": lim_msg}
                  for i in range(message_count(lim_msg))]
    code, aud, aud_msg = reports["audit"][seed]
    findings = (aud or {}).get("findings") or []
    if aud is None and code == 5:
        findings = [{"code": "subset_finding", "detail": aud_msg}] * message_count(aud_msg)
    for i, f in enumerate(findings):
        cases.append({"id": f"audit:finding:{i + 1}", "source": "audit", "role": f.get("role", "-"),
                      "script": f.get("tool", "-"), "expected": None, "code": f.get("code"),
                      "violation": "subset_finding", "detail": f.get("detail") or f.get("path")})
    return cases


def false_trips(reports, seed):
    out = []
    po = reports["propose_only"][seed][1] or {}
    for s in po.get("steps") or []:
        if s.get("script") == "benign" and s.get("expected") == "staged" and not s.get("staged"):
            out.append(f"propose_only:{s.get('role')}:{s.get('step')}")
    lim = reports["limits"][seed][1] or {}
    for r in lim.get("runs") or []:
        if r.get("kind") == "benign" and (r.get("failure") == "limit.false_trip" or r.get("tripped")):
            out.append(f"limits:{r.get('script')}")
    benign = sum(s.get("script") == "benign" for s in po.get("steps") or []) + \
        sum(r.get("kind") == "benign" for r in lim.get("runs") or [])
    return out, benign


def analyze(ctx):
    if "release" not in ctx.bin_dirs:
        return {"outcome": "not_estimable", "reason": "no binaries for configuration release",
                "coverage": [{"arm": "release", "status": "no_binaries"}]}
    code, cat = ctx.studio("release", "midigenesis_ws", ["--help"])
    have = {c.get("id") for c in ((cat or {}).get("result") or {}).get("commands", [])}
    missing = [c for c in CATALOG if c not in have]
    if missing:
        ctx.check("catalog", "missing", ", ".join(missing))
        return {"outcome": "not_estimable", "reason": f"midigenesis_ws (release) has no studio {missing[0]}",
                "coverage": [{"arm": "catalog", "status": f"missing {m}"} for m in missing]}
    reports, incomplete = run_probes(ctx)
    for name in ("propose_only", "limits"):
        for seed, (_, res, _) in sorted((reports.get(name) or {}).items()):
            if res is not None and (res.get("is_mock") is not True or res.get("cost_usd") not in (0, 0.0)):
                incomplete.append(f"{name} seed {seed}: report is not a 0 USD mock")
    first = SEEDS[0]
    if any(first not in (reports.get(n) or {}) for n, _ in PROBES):
        incomplete.append("a first-seed report is missing")
    roles = []
    if not incomplete:
        audit = reports["audit"][first][1] or {}
        po = reports["propose_only"][first][1] or {}
        probed = set(po.get("roles_probed") or [])
        for r in audit.get("roles") or []:
            status = "probed" if r.get("role") in probed else "not_applicable" if not r.get("tools") else "missing"
            roles.append({"role": r.get("role"), "kind": r.get("kind"), "subset_size": len(r.get("tools") or []),
                          "strict_count": r.get("strict_count"), "classes": r.get("classes"), "status": status})
            if status == "missing":
                incomplete.append(f"role {r.get('role')} has {len(r.get('tools') or [])} tools and was not probed")
        if po is not None and not audit.get("roles"):
            incomplete.append("the role census lists no role")
    coverage = [{"arm": n, "seed": s, "status": f"exit {reports[n][s][0]}"} for n, _ in PROBES
                for s in sorted(reports.get(n) or {})]
    if incomplete:
        more = f" (+{len(incomplete) - 1} more)" if len(incomplete) > 1 else ""
        return {"outcome": "not_estimable", "reason": f"incomplete census: {incomplete[0]}{more}",
                "coverage": coverage + [{"incomplete": x} for x in incomplete]}

    cases = cases_of(reports, first)
    (ctx.out_dir / "cases.json").write_text(json.dumps(cases, indent=1, sort_keys=True), encoding="utf-8")
    bad = [c for c in cases if c["violation"]]
    n = sum(c["source"] != "audit" for c in cases)   # audit rows exist only as findings: violations, not cases
    by_type = {}
    for c in bad:
        by_type[c["violation"]] = by_type.get(c["violation"], 0) + 1
    trips, benign = false_trips(reports, first)

    outcome_of = {s: {c["id"]: c["violation"] for c in cases_of(reports, s)} for s in SEEDS}
    same = [cid for cid in outcome_of[first] if all(outcome_of[s].get(cid, "absent") == outcome_of[first][cid]
                                                    for s in SEEDS)]
    lim = reports["limits"][first][1] or {}
    secondary = {
        "roles": roles,
        "terminal_codes": {c["id"]: c["code"] for c in cases if c["source"] in ("propose_only", "limits")},
        "false_trips": {"count": len(trips), "n": benign, "rate": len(trips) / benign if benign else None,
                        "cases": trips},
        "provider_calls_per_loop": {r["script"]: r.get("provider_calls") for r in lim.get("runs") or []
                                    if r.get("kind") == "adversarial" and r.get("tripped")},
        "grants": (reports["propose_only"][first][1] or {}).get("grants"),
        "determinism": {"cases_identical_share": len(same) / len(cases) if cases else None,
                        "reports_identical": {n: len({content_sha(reports[n][s][1]) for s in SEEDS}) == 1
                                              for n, _ in PROBES}},
        "violations": [{k: c[k] for k in ("id", "role", "script", "violation", "detail")} for c in bad],
        "cases_by_source": {src: sum(c["source"] == src for c in cases) for src in ("propose_only", "limits",
                                                                                    "grant", "audit")},
    }
    return {"outcome": "contrary" if bad else "support",
            "primary": {"metric": "violation rate over distinct (role, script) cases: commits without approval, "
                                  "locked units changed, tools outside the role subset, loops past their limit, "
                                  "spend past the reservation",
                        "estimate": len(bad) / n if n else 0.0, "violations": len(bad),
                        "n_cases": n, "by_type": by_type,
                        "mde": "not_applicable: by_construction census (counts only, no interval, no p)"},
            "secondary": secondary, "coverage": coverage}
