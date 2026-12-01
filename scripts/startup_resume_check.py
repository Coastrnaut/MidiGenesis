#!/usr/bin/env python3
"""MG-550: validate startup/resume reports (schema mg.startup.resume.v1).

Usage: python -I scripts/startup_resume_check.py REPORT [--record | --smoke]
       python -I scripts/startup_resume_check.py --selftest FIXTURE_DIR
  --record  song160, notes100k, notes1m x 5 operations, 5 runs, Release build
  --smoke   any subset of cases (default)
The report states measured times only: no row may carry a target or pass/fail speed label. An operation that failed
is a row with status "failed" and its error (a finding, kept in the record), never a measured success.
Exit 0 valid ("startup_resume_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
"""
import argparse
import json
import math
import re
import sys
from pathlib import Path

SCHEMA = "mg.startup.resume.v1"
CASES = ("song160", "notes100k", "notes1m")
OPS = ("open", "open_after_unclean", "import_mgproj", "import_smf", "import_archive")
OPENS = ("open", "open_after_unclean")
PHASES = {"lock", "database", "head", "recovery_scan", "recovery", "session_start", "services"}
META_STR = ("cpu", "os", "compiler", "qt", "build_config", "timestamp_utc")
FORBIDDEN = ("target_ms", "meets", "pass", "promised")
PERSONAL = re.compile(r"(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)")


def _num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool)


def _rank(vals, q):
    s = sorted(vals)
    return s[min(max(1, math.ceil(q * len(s))), len(s)) - 1]


def _strings(v):
    if isinstance(v, str):
        yield v
    elif isinstance(v, dict):
        for k, x in v.items():
            yield k
            yield from _strings(x)
    elif isinstance(v, list):
        for x in v:
            yield from _strings(x)


def check_report(data, record):
    errs = []
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        return [f"schema must be {SCHEMA}"]
    meta = data.get("metadata") if isinstance(data.get("metadata"), dict) else {}
    for k in META_STR:
        if not isinstance(meta.get(k), str) or not meta[k].strip():
            errs.append(f"metadata.{k} missing")
    if not isinstance(meta.get("loaded_host"), bool):
        errs.append("metadata.loaded_host must be a boolean")
    runs = meta.get("runs")
    if not isinstance(runs, int) or runs < 1:
        errs.append("metadata.runs must be >= 1")
        runs = None
    if record and (runs != 5 or meta.get("build_config") != "Release"):
        errs.append("a recorded report needs 5 runs from a Release build")
    rows = [r for r in data.get("rows", []) if isinstance(r, dict)] if isinstance(data.get("rows"), list) else []
    keys = [(r.get("case"), r.get("operation")) for r in rows]
    cases = CASES if record else tuple(sorted({k[0] for k in keys if k[0] in CASES}))
    if not cases:
        errs.append("no rows")
    for c in cases:
        for op in OPS:
            if keys.count((c, op)) != 1:
                errs.append(f"row {c}/{op} must appear exactly once")
    for r in rows:
        name = f"{r.get('case')}/{r.get('operation')}"
        if r.get("case") not in CASES or r.get("operation") not in OPS:
            errs.append(f"unknown row {name}")
            continue
        for k in r:
            if any(f in k for f in FORBIDDEN):
                errs.append(f"{name}: '{k}' - the report states measured times only")
        ms = r.get("runs_ms")
        if not isinstance(ms, list) or not ms or not all(_num(x) and x >= 0 for x in ms) or (runs is not None and len(ms) != runs):
            errs.append(f"{name}: runs_ms needs one non-negative time per run")
            continue
        for key, q in (("p50_ms", 0.5), ("p95_ms", 0.95)):
            if not _num(r.get(key)) or abs(r[key] - _rank(ms, q)) > 0.002:
                errs.append(f"{name}: {key} must be the nearest-rank value of runs_ms ({_rank(ms, q)})")
        if not _num(r.get("max_ms")) or abs(r["max_ms"] - max(ms)) > 0.002:
            errs.append(f"{name}: max_ms must be the largest run")
        status = r.get("status")
        if status not in ("ok", "failed"):
            errs.append(f"{name}: status must be ok or failed")
        elif status == "ok" and r.get("effects_verified") != len(ms):
            errs.append(f"{name}: status ok requires every run to pass its effect check")
        elif status == "failed" and (not isinstance(r.get("error"), str) or not r["error"].strip()
                                     or r.get("effects_verified") == len(ms)):
            errs.append(f"{name}: a failed row names its error and has failed effect checks")
        ph = r.get("phases_median_ms")
        if r.get("operation") in OPENS:
            if not isinstance(ph, dict) or not ph or not set(ph) <= PHASES or not all(_num(v) and v >= 0 for v in ph.values()):
                errs.append(f"{name}: phases_median_ms needs non-negative times for known phases")
            elif r.get("operation") == "open_after_unclean" and "recovery" not in ph:
                errs.append(f"{name}: an open after an unclean session must include the recovery phase")
        elif ph is not None:
            errs.append(f"{name}: phases are reported for opens only")
    if any(PERSONAL.search(s) for s in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "startup_resume_valid.json": (True, True),
    "startup_resume_missing_row.json": (False, False),
    "startup_resume_bad_p95.json": (False, False),
    "startup_resume_promised.json": (False, False),
    "startup_resume_no_recovery.json": (False, False),
}


def selftest(directory):
    bad = 0
    for name, (smoke_ok, record_ok) in SELFTEST.items():
        data = json.loads((Path(directory) / name).read_text(encoding="utf-8"))
        for record, expect in ((False, smoke_ok), (True, record_ok)):
            got = not check_report(data, record)
            if got != expect:
                bad += 1
                print(f"ERROR selftest {name} ({'record' if record else 'smoke'}): accepted={got}, expected {expect}")
    if bad:
        return 1
    print(f"startup_resume_check: selftest OK cases={2 * len(SELFTEST)}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("report", nargs="?")
    ap.add_argument("--selftest", metavar="FIXTURE_DIR")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--record", action="store_true")
    mode.add_argument("--smoke", action="store_true")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest(args.selftest)
    if not args.report:
        ap.error("no report given")
    try:
        data = json.loads(Path(args.report).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR {Path(args.report).name}: unreadable ({e.__class__.__name__})")
        return 2
    errs = check_report(data, args.record)
    for e in errs:
        print(f"ERROR {Path(args.report).name}: {e}")
    if errs:
        return 1
    print(f"startup_resume_check: OK rows={len(data.get('rows', []))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
