"""E13 telemetry and stored-attempt mining (MG-778, R6-046): registered analysis, run by run_experiment.py.

A census of the recorded provider calls: every record comes from the R6-220 loader (corpus.load), never from an
evidence file read here. Per provider and call class (record kind and arm): calls, calls with a result, cap stops,
refusals, malformed replies, the stop-reason table and usage completeness; per provider and class a cost table; the
RT-C12-1 verdict from the loader's census; per-source parity with that census; and the field completeness of
`studio audit export` on the committed mock audit. Counts and proportions only: no interval, no p (frozen set).

Definitions (spec FR-009): cap stop = a recorded stop reason max_tokens or length; refusal = stop reason `refusal` or
status `refused`; malformed reply = loader reason stage_unusable/stage_file_mismatch or a status beginning with
invalid, malformed or parse; usage incomplete = input or output tokens not recorded. Outcome (FR-011): not_estimable
when a recorded source is absent, contrary when parity or a provided paper figure differs, null when no call record
has a result, support otherwise.
"""
import statistics

import corpus

AUDIT_FIXTURE = "tests/fixtures/r6/e13/mock-session-audit.json"
AUDIT_FIELDS = ("provider", "model", "class", "stop_reason", "millis", "usd", "tokens.reported")
TOO_FEW = 5
MALFORMED_REASONS = ("stage_unusable", "stage_file_mismatch")
MALFORMED_STATUS = ("invalid", "malformed", "parse")

try:  # the paper's stated figures, when research provides them: {provider: {"cap_hits": n, "refusals": n}}
    from paper_figures import FIGURES
except ImportError:
    FIGURES = None


def call_class(r) -> str:
    return f"{r['kind']}:{r['arm'] or '-'}"


def classify(records) -> dict:
    """{(provider, class): row} over the given loader records; no record is dropped."""
    rows = {}
    for r in records:
        key = (r["provider"] or "-", call_class(r))
        row = rows.setdefault(key, {"provider": key[0], "class": key[1], "calls": 0, "with_result": 0,
                                    "cap_stops": 0, "refusals": 0, "malformed": 0, "usage_incomplete": 0,
                                    "stop_reasons": {}, "labels": set(), "by_source": {}})
        stops = [s for s in r["stop_reasons"] or [] if s is not None]
        status = str(r["status"] or "")
        row["calls"] += 1
        row["with_result"] += r["reason"] != "no_result"
        row["cap_stops"] += bool(set(stops) & set(corpus.CAP_STOPS))
        row["refusals"] += "refusal" in stops or status == "refused"
        row["malformed"] += r["reason"] in MALFORMED_REASONS or status.startswith(MALFORMED_STATUS)
        row["usage_incomplete"] += r["input_tokens"] is None or r["output_tokens"] is None
        for s in stops or ["(none)"]:
            row["stop_reasons"][s] = row["stop_reasons"].get(s, 0) + 1
        row["labels"].add(r["label"])
        src = row["by_source"].setdefault(r["source"], {})
        src[r["kind"]] = src.get(r["kind"], 0) + 1
    return rows


def parity(rows, census) -> dict:
    """Per source and kind: the classified count against the loader's source census (the falsifier)."""
    ours = {}
    for row in rows.values():
        for sid, kinds in row["by_source"].items():
            for kind, n in kinds.items():
                ours.setdefault(sid, {}).setdefault(kind, 0)
                ours[sid][kind] += n
    theirs = {sid: dict(s["records"]) for sid, s in census["sources"].items()}
    diffs = []
    for sid in sorted(set(ours) | set(theirs)):
        for kind in sorted(set(ours.get(sid, {})) | set(theirs.get(sid, {}))):
            a, b = ours.get(sid, {}).get(kind, 0), theirs.get(sid, {}).get(kind, 0)
            if a != b:
                diffs.append({"source": sid, "kind": kind, "table": a, "census": b})
    return {"ok": not diffs, "differences": diffs,
            "by_source": {sid: {k: [ours.get(sid, {}).get(k, 0), n] for k, n in sorted(kinds.items())}
                          for sid, kinds in sorted(theirs.items())}}


def share(n, d):
    return round(n / d, 6) if d else None


def cost_table(records) -> list:
    groups = {}
    for r in records:
        groups.setdefault((r["provider"] or "-", call_class(r)), []).append(r)
    out = []
    for (prov, cls), rs in sorted(groups.items()):
        ms = [r["millis"] for r in rs if isinstance(r["millis"], (int, float))]
        usd = [r["usd"] for r in rs if isinstance(r["usd"], (int, float))]
        out.append({"provider": prov, "class": cls, "n": len(rs),
                    "input_tokens": sum(r["input_tokens"] or 0 for r in rs),
                    "output_tokens": sum(r["output_tokens"] or 0 for r in rs),
                    "usd_recorded": round(sum(usd), 6), "usd_unknown": len(rs) - len(usd),
                    "wall_ms_median": statistics.median(ms) if ms else None, "wall_ms_total": sum(ms),
                    "wall_ms_unknown": len(rs) - len(ms)})
    return out


def audit_export(ctx) -> dict:
    """Field completeness of `studio audit export` on the mock audit (dry run: nothing written)."""
    if not ctx.bin_dirs.get("release"):
        return {"ran": False, "reason": "no studio binaries (dry run without --dev-bin)"}
    code, env = ctx.studio("release", "midigenesis_studio_core",
                           ["audit", "export", str(ctx.root / AUDIT_FIXTURE), "--out",
                            str(ctx.out_dir / "audit-calls.jsonl"), "--dry-run"])
    if code is None or env is None:
        ctx.exclude("audit_export", "timeout" if code is None else f"crash exit {code}")
        return {"ran": False, "reason": "excluded technical failure", "exit": code}
    calls = (env.get("result") or {}).get("calls") or []

    def present(c, field):
        v = c
        for part in field.split("."):
            v = v.get(part) if isinstance(v, dict) else None
        return v not in (None, "")

    return {"ran": True, "exit": code, "ok": env.get("ok"), "calls": len(calls),
            "fields": {f: share(sum(present(c, f) for c in calls), len(calls)) for f in AUDIT_FIELDS}}


def paper_comparison(rows) -> dict:
    if FIGURES is None:
        return {"made": False, "note": "no paper_figures.py beside the analysis: comparison not made"}
    calls = {}
    for row in rows.values():
        if row["class"].startswith("call:"):
            p = calls.setdefault(row["provider"], {"cap_hits": 0, "refusals": 0})
            p["cap_hits"] += row["cap_stops"]
            p["refusals"] += row["refusals"]
    diffs = [{"provider": prov, "figure": k, "paper": v, "census": calls.get(prov, {}).get(k, 0)}
             for prov, figs in sorted(FIGURES.items()) for k, v in sorted(figs.items())
             if calls.get(prov, {}).get(k, 0) != v]
    return {"made": True, "differences": diffs}


def analyze(ctx):
    missing = corpus.missing_local_sources(ctx.root)
    if missing:
        ctx.check("recorded_sources", "missing", f"{len(missing)} listed source(s) absent from this checkout")
        audit = audit_export(ctx)
        return {"outcome": "not_estimable",
                "reason": f"recorded sources absent from this checkout ({len(missing)}; recorded evidence is local "
                          "only, owner 2026-12-05): no census without them",
                "coverage": [{"source_path": p, "present": False} for p in missing]
                + [{"arm": "audit_export", "ran": audit.get("ran"), "detail": audit.get("reason", "ran")}],
                "secondary": {"audit_export": audit}}
    c = corpus.load(ctx.root)
    census = c.census()
    records = list(c.iter_records())
    rows = classify(records)
    par = parity(rows, census)
    table = []
    for key in sorted(rows):
        row = dict(rows[key], labels=sorted(rows[key]["labels"]),
                   stop_reasons=dict(sorted(rows[key]["stop_reasons"].items())))
        row["cap_share"] = share(row["cap_stops"], row["with_result"])
        table.append(row)
    calls = [r for r in table if r["class"].startswith("call:")]
    with_result = sum(r["with_result"] for r in calls)
    cap = sum(r["cap_stops"] for r in calls)
    by_provider = {}
    for r in table:
        p = by_provider.setdefault(r["provider"], {"refusals": 0, "malformed": 0})
        p["refusals"] += r["refusals"]
        p["malformed"] += r["malformed"]
    paper = paper_comparison(rows)
    audit = audit_export(ctx)
    ctx.check("census_parity", "ok" if par["ok"] else "differs", f"{len(par['differences'])} difference(s)")
    if not par["ok"] or paper.get("differences"):
        outcome, reason = "contrary", ("census parity failed (a recorded record is missing from the table)"
                                       if not par["ok"] else "paper figures differ from the census")
    elif with_result == 0:
        outcome, reason = "null", "too few records: no call record has a result"
    else:
        outcome, reason = "support", None
    res = {
        "outcome": outcome,
        "primary": {"metric": "cap_hit_share (calls whose recorded stop reason is the token cap / calls with a result)",
                    "estimate": share(cap, with_result) if with_result else 0.0,
                    "mde": "not_applicable: census of a frozen set (no interval, no p)",
                    "cap_stops": cap, "n_calls_with_result": with_result, "by_provider_class": table},
        "secondary": {"refusals_and_malformed_by_provider": dict(sorted(by_provider.items())),
                      "usage_incomplete": {f"{r['provider']}|{r['class']}": [r["usage_incomplete"], r["calls"]]
                                           for r in table},
                      "cost_by_provider_class": cost_table(records),
                      "rt_c12_1": census["output_caps"],
                      "too_few": [{"provider": r["provider"], "class": r["class"], "calls": r["calls"]}
                                  for r in table if r["calls"] < TOO_FEW],
                      "audit_export": audit, "paper_comparison": paper,
                      "basis": census["basis"], "records_total": census["records"]["total"]},
        "census_parity": par,
    }
    if reason:
        res["reason"] = reason
    return res
