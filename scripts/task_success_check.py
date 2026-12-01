#!/usr/bin/env python3
"""MG-552 task success report checker (contract: specs/552-mg-552-task-success-harness/contracts/task-success-report.md).

Usage:
  task_success_check.py REPORT [--require id,id] [--record] [--require-acceptance journey:condition=status;...]
  task_success_check.py --selftest DIR

The report comes from tests/tools/task_harness (scripted automation of the real studio). The checker recomputes every
statistic from the runs and rejects reports that claim a human result, hide gaps, carry unstable interaction counts,
time without host load, or leak personal paths.
"""
import json
import re
import statistics
import sys
from pathlib import Path

SCHEMA = "mg.task.success.v1"
COUNT_KEYS = ("clicks", "key_chords", "keystrokes", "typed_chars", "dialogs")
OUTCOMES = ("ok", "refused_expected", "error", "gap")
RUN_OUTCOMES = ("completed", "completed_with_gaps", "failed")
ACCEPT = ("met", "not_met", "gap")
CLAIMS = ("usability score", "users found", "participants", "sus score", "satisfaction score", "learnability")
PROFILE = re.compile(r"[A-Za-z]:[\\/]+Users[\\/]", re.IGNORECASE)
EMAIL = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
OWNER = re.compile(r"^MG-\d{3}$")


class Fail(Exception):
    pass


def strings(o):
    if isinstance(o, str):
        yield o
    elif isinstance(o, dict):
        for k, v in o.items():
            yield k
            yield from strings(v)
    elif isinstance(o, list):
        for v in o:
            yield from strings(v)


def need(cond, why):
    if not cond:
        raise Fail(why)


def close(a, b):
    return abs(float(a) - float(b)) <= 1e-6


def totals_of(steps):
    t = {k: 0 for k in COUNT_KEYS}
    t["primary"] = 0
    t["steps"] = 0
    for s in steps:
        for k in COUNT_KEYS:
            t[k] += int(s["counts"][k])
        t["primary"] += 1 if s.get("primary") else 0
        t["steps"] += 1
    return t


def check_report(rep, require=(), record=False, require_acceptance=()):
    need(rep.get("schema") == SCHEMA, "schema")
    need(rep.get("scripted") is True, "scripted flag")
    label = rep.get("label", "")
    need("scripted" in label and "not a usability result" in label, "label")
    need(bool(str(rep.get("method", "")).strip()), "method")
    label_lower = label.lower()
    for s in strings(rep):
        low = s.lower()
        if s == label:
            continue
        for c in CLAIMS:
            need(c not in low or c in label_lower, f"human-result claim '{c}'")
        need(not PROFILE.search(s), "user-profile path")
        need(not EMAIL.search(s), "e-mail address")
    counts_only = rep.get("counts_only")
    need(isinstance(counts_only, bool), "counts_only")
    runs = int(rep.get("runs", 0))
    need(runs >= 1, "runs")
    host = rep.get("host", {})
    if not counts_only:
        b = host.get("busy_fraction_before")
        need(isinstance(b, (int, float)) and 0 <= b <= 1, "host load")
    journeys = rep.get("journeys")
    need(isinstance(journeys, list) and journeys, "journeys")
    ids = [j.get("id") for j in journeys]
    need(len(ids) == len(set(ids)), "duplicate journey")
    for r in require:
        need(r in ids, f"missing journey {r}")
    for (rj, _rc, _rs) in require_acceptance:
        need(rj in ids, f"missing journey {rj}")
    for j in journeys:
        jid = j.get("id")
        need(OWNER.match(str(j.get("feature", ""))), f"{jid}: feature")
        jr = j.get("runs", [])
        need(len(jr) == runs, f"{jid}: run count")
        attempted = errors = refused = gaps = completed = 0
        first_totals = None
        stable = True
        times = []
        acc_conds = None
        acceptance_seen = {}
        for r in jr:
            steps = r.get("steps", [])
            need(steps, f"{jid}: run without steps")
            run_err = False
            run_gap = False
            for s in steps:
                o = s.get("outcome")
                need(o in OUTCOMES, f"{jid}: step outcome {o}")
                need(all(isinstance(s.get("counts", {}).get(k), int) for k in COUNT_KEYS), f"{jid}: step counts")
                if o == "gap":
                    need(bool(str(s.get("missing", "")).strip()), f"{jid}: gap without missing")
                    need(OWNER.match(str(s.get("owner", ""))), f"{jid}: gap owner")
                    gaps += 1
                    run_gap = True
                    continue
                attempted += 1
                if o == "error":
                    errors += 1
                    run_err = True
                if o == "refused_expected":
                    refused += 1
            oracles = r.get("oracles", [])
            need(oracles, f"{jid}: run without oracle")
            oracle_fail = any(not o.get("ok") for o in oracles)
            expect = "failed" if (run_err or oracle_fail) else ("completed_with_gaps" if run_gap else "completed")
            need(r.get("outcome") == expect, f"{jid}: run outcome {r.get('outcome')} != {expect}")
            # MG-553 acceptance records (optional per run)
            acc = r.get("acceptance", [])
            conds = []
            for a in acc:
                st, cond = a.get("status"), str(a.get("condition", "")).strip()
                need(st in ACCEPT and cond and str(a.get("evidence", "")).strip(), f"{jid}: acceptance record")
                need(cond not in conds, f"{jid}: acceptance condition {cond} repeated")
                conds.append(cond)
                if st == "not_met":
                    need(expect == "failed", f"{jid}: acceptance {cond} not met in a run that did not fail")
                if st == "gap":
                    need(run_gap, f"{jid}: acceptance {cond} is a gap but the run has no gap step")
                acceptance_seen.setdefault(cond, set()).add(st)
            if acc_conds is None:
                acc_conds = sorted(conds)
            else:
                need(sorted(conds) == acc_conds, f"{jid}: runs list different acceptance conditions")
            if expect != "failed":
                completed += 1
            t = totals_of(steps)
            need(r.get("totals") == t, f"{jid}: run totals")
            if first_totals is None:
                first_totals = t
            elif t != first_totals:
                stable = False
            if counts_only:
                need(r.get("elapsed_ms") is None, f"{jid}: timing in counts-only report")
            else:
                e = r.get("elapsed_ms")
                need(isinstance(e, (int, float)) and e > 0, f"{jid}: elapsed")
                times.append(float(e))
        st = j.get("stats", {})
        need(st.get("runs") == runs and st.get("completed") == completed, f"{jid}: completed")
        need(close(st.get("completion_rate", -1), completed / runs), f"{jid}: completion rate")
        need(st.get("attempted_steps") == attempted and st.get("error_steps") == errors, f"{jid}: step totals")
        need(close(st.get("step_error_rate", -1), errors / attempted if attempted else 0.0), f"{jid}: step error rate")
        need(st.get("refused_expected") == refused and st.get("gap_steps") == gaps, f"{jid}: refused/gaps")
        need(stable and st.get("counts_stable") is True, f"{jid}: interaction counts differ between runs")
        need(st.get("interactions") == first_totals, f"{jid}: interactions")
        if counts_only:
            need(st.get("time_ms") is None, f"{jid}: time in counts-only report")
        else:
            tm = st.get("time_ms") or {}
            need(close(tm.get("median", -1), statistics.median(times)) and close(tm.get("min", -1), min(times))
                 and close(tm.get("max", -1), max(times)), f"{jid}: time statistics")
        listed = j.get("gaps", [])
        need(len({(g.get("step"), g.get("owner")) for g in listed}) == len({(s["id"], s.get("owner")) for r in jr for s in r["steps"] if s["outcome"] == "gap"}),
             f"{jid}: gap list")
        if record:
            need(completed == runs, f"{jid}: not completed in every run")
        for (rj, rc, rs) in require_acceptance:
            if rj == jid:
                need(acceptance_seen.get(rc) == {rs}, f"{jid}: acceptance {rc} is {sorted(acceptance_seen.get(rc, set()))}, required {rs}")
    if record:
        need(not counts_only and rep.get("build_config") == "Release" and runs >= 3, "record needs a timed Release report with >= 3 runs")
    return len(journeys), runs


def selftest(d):
    d = Path(d)
    valid = json.loads((d / "task_success_valid.json").read_text(encoding="utf-8"))
    check_report(valid, require=("first_song", "edit"))
    check_report(valid, record=True)
    cases = 2
    for f in sorted(d.glob("task_success_*.json")):
        if f.name == "task_success_valid.json":
            continue
        rep = json.loads(f.read_text(encoding="utf-8"))
        require = ("no_such_journey",) if "missing" in f.name else ()
        record = "record" in f.name
        try:
            check_report(rep, require=require, record=record)
        except Fail:
            cases += 1
            continue
        print(f"task_success_check: selftest FAIL {f.name} accepted")
        return 1
    print(f"task_success_check: selftest OK cases={cases}")
    return 0


def main(argv):
    if len(argv) >= 2 and argv[0] == "--selftest":
        return selftest(argv[1])
    if not argv:
        print(__doc__)
        return 2
    path = argv[0]
    require = ()
    require_acceptance = []
    record = False
    i = 1
    while i < len(argv):
        if argv[i] == "--require" and i + 1 < len(argv):
            require = tuple(x for x in argv[i + 1].split(",") if x)
            i += 2
        elif argv[i] == "--require-acceptance" and i + 1 < len(argv):
            for item in argv[i + 1].split(";"):
                j, rest = item.split(":", 1)
                c, s = rest.split("=", 1)
                require_acceptance.append((j, c, s))
            i += 2
        elif argv[i] == "--record":
            record = True
            i += 1
        else:
            print(f"task_success_check: FAIL unknown argument {argv[i]}")
            return 2
    try:
        rep = json.loads(Path(path).read_text(encoding="utf-8"))
        n, r = check_report(rep, require, record, tuple(require_acceptance))
    except (Fail, OSError, ValueError, KeyError, TypeError) as e:
        print(f"task_success_check: FAIL {e}")
        return 1
    print(f"task_success_check: OK journeys={n} runs={r}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
