#!/usr/bin/env python3
"""MG-544: validate frame-budget reports (schema mg.frame.budget.v1).

Usage: python -I scripts/frame_budget_check.py REPORT [--record | --smoke]
       python -I scripts/frame_budget_check.py --selftest FIXTURE_DIR
  --record  all 3 cases x 3 gestures x 2 paths, 3 runs, >= 120 frames per run (notes1m >= 24), Release build
  --smoke   any subset of cases (default)
Exit 0 valid ("frame_budget_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA = "mg.frame.budget.v1"
CASES = ("song160", "notes100k", "notes1m")
GESTURES = ("scroll", "zoom", "overlay")
PATHS = ("raster", "accelerated")
TARGETS = (16.7, 33.0)
META_STR = ("cpu", "os", "compiler", "qt", "build_config", "platform", "timestamp_utc")
PERSONAL = re.compile(r"(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)")


def _num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool)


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
    runs = meta.get("runs")
    frames = meta.get("frames")
    if not isinstance(runs, int) or runs < 1:
        errs.append("metadata.runs must be >= 1")
        runs = None
    if not isinstance(frames, int) or frames < 1:
        errs.append("metadata.frames must be >= 1")
    for k in ("software_gl", "remote_session", "loaded_host"):
        if not isinstance(meta.get(k), bool):
            errs.append(f"metadata.{k} must be a boolean")
    if data.get("targets_ms") != list(TARGETS):
        errs.append("targets_ms must be [16.7, 33.0]")
    if record:
        if runs != 3:
            errs.append("a recorded report needs 3 runs")
        if meta.get("build_config") != "Release":
            errs.append("a recorded report must come from a Release build")
    rows = data.get("rows") if isinstance(data.get("rows"), list) else []
    keys = [(r.get("case"), r.get("gesture"), r.get("path")) for r in rows if isinstance(r, dict)]
    cases = CASES if record else tuple(sorted({k[0] for k in keys if k[0] in CASES}))
    if not cases:
        errs.append("no rows")
    for c in cases:
        for g in GESTURES:
            for p in PATHS:
                n = keys.count((c, g, p))
                if n != 1:
                    errs.append(f"row {c}/{g}/{p} must appear exactly once (found {n})")
    for r in rows:
        if not isinstance(r, dict):
            errs.append("row is not an object")
            continue
        name = f"{r.get('case')}/{r.get('gesture')}/{r.get('path')}"
        if r.get("case") not in CASES or r.get("gesture") not in GESTURES or r.get("path") not in PATHS:
            errs.append(f"unknown row {name}")
            continue
        rf = r.get("frames")
        if not isinstance(rf, int) or rf < 1:
            errs.append(f"{name}: frames must be >= 1")
        elif record and rf < (24 if r.get("case") == "notes1m" else 120):
            errs.append(f"{name}: a recorded report needs >= {24 if r.get('case') == 'notes1m' else 120} frames per run")
        status = r.get("status")
        if status == "not_available":
            if r.get("path") != "accelerated":
                errs.append(f"{name}: only the accelerated path may be not_available")
            if r.get("runs") or "meets_16_7" in r or "meets_33" in r:
                errs.append(f"{name}: a not_available row carries no runs or labels")
            continue
        if status != "measured":
            errs.append(f"{name}: status must be measured or not_available")
            continue
        if r.get("path") == "accelerated" and not str(meta.get("gl_renderer", "")).strip():
            errs.append(f"{name}: measured accelerated row without gl_renderer")
        rr = r.get("runs")
        if not isinstance(rr, list) or (runs is not None and len(rr) != runs):
            errs.append(f"{name}: needs exactly {runs} runs")
            continue
        p95s = []
        for i, run in enumerate(rr):
            vals = [run.get(k) for k in ("p50_ms", "p95_ms", "max_ms")] if isinstance(run, dict) else []
            if len(vals) != 3 or not all(_num(v) for v in vals) or not (0 <= vals[0] <= vals[1] <= vals[2]):
                errs.append(f"{name}: run {i + 1} needs 0 <= p50 <= p95 <= max")
            else:
                p95s.append(vals[1])
        if len(p95s) == len(rr) and p95s:
            med = sorted(p95s)[(len(p95s) - 1) // 2]
            if not _num(r.get("p95_median_ms")) or abs(r["p95_median_ms"] - med) > 1e-6:
                errs.append(f"{name}: p95_median_ms must be the median of the run p95 values ({med})")
            if not _num(r.get("p95_spread_ms")) or abs(r["p95_spread_ms"] - (max(p95s) - min(p95s))) > 1e-6:
                errs.append(f"{name}: p95_spread_ms must be max - min of the run p95 values")
            if r.get("meets_16_7") is not (med <= 16.7):
                errs.append(f"{name}: meets_16_7 disagrees with p95 {med}")
            if r.get("meets_33") is not (med <= 33.0):
                errs.append(f"{name}: meets_33 disagrees with p95 {med}")
        if r.get("gesture") == "overlay" and not (isinstance(r.get("overlay_batches"), int) and r["overlay_batches"] > 0):
            errs.append(f"{name}: overlay frames must contain overlay drawing commands")
    if any(PERSONAL.search(s) for s in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "frame_budget_valid.json": (True, True),
    "frame_budget_missing_row.json": (False, False),
    "frame_budget_bad_label.json": (False, False),
    "frame_budget_bad_runs.json": (False, False),
    "frame_budget_no_overlay.json": (False, False),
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
    print(f"frame_budget_check: selftest OK cases={2 * len(SELFTEST)}")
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
    print(f"frame_budget_check: OK rows={len(data.get('rows', []))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
