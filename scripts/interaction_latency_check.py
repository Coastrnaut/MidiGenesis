#!/usr/bin/env python3
"""MG-545: validate interaction-latency reports (schema mg.interaction.latency.v1).

Usage: python -I scripts/interaction_latency_check.py REPORT [--record | --smoke]
       python -I scripts/interaction_latency_check.py --selftest FIXTURE_DIR
  --record  3 cases x 5 interactions, 3 runs, Release build
  --smoke   any subset of cases (default)
Exit 0 valid ("interaction_latency_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA = "mg.interaction.latency.v1"
# v2 (MG-547 drag-release fix): adds store_ui_block (longest single UI-thread event-processing stretch between the
# release and the durable commit, i.e. what the person feels while the version is stored; 100 ms target applies) and
# metadata autosave_debounce_ms / store_off_ui_thread.
SCHEMA_V2 = "mg.interaction.latency.v2"
CASES = ("song160", "notes100k", "notes1m")
INTERACTIONS = ("hit_test_core", "click_select", "drag_preview", "commit", "durable_flush")
INTERACTIONS_V2 = INTERACTIONS + ("store_ui_block",)
TARGETED = ("click_select", "drag_preview", "commit", "store_ui_block")
TARGET_MS = 100.0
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
    if not isinstance(data, dict) or data.get("schema") not in (SCHEMA, SCHEMA_V2):
        return [f"schema must be {SCHEMA} or {SCHEMA_V2}"]
    v2 = data["schema"] == SCHEMA_V2
    interactions = INTERACTIONS_V2 if v2 else INTERACTIONS
    meta = data.get("metadata") if isinstance(data.get("metadata"), dict) else {}
    if v2:
        d = meta.get("autosave_debounce_ms")
        if not isinstance(d, int) or isinstance(d, bool) or not 0 <= d <= 2000:
            errs.append("metadata.autosave_debounce_ms must be 0..2000")
        if not isinstance(meta.get("store_off_ui_thread"), bool):
            errs.append("metadata.store_off_ui_thread must be a boolean")
    for k in META_STR:
        if not isinstance(meta.get(k), str) or not meta[k].strip():
            errs.append(f"metadata.{k} missing")
    runs = meta.get("runs")
    if not isinstance(runs, int) or runs < 1:
        errs.append("metadata.runs must be >= 1")
        runs = None
    if not isinstance(meta.get("loaded_host"), bool):
        errs.append("metadata.loaded_host must be a boolean")
    if data.get("target_ms") != TARGET_MS:
        errs.append("target_ms must be 100")
    if record:
        if runs != 3:
            errs.append("a recorded report needs 3 runs")
        if meta.get("build_config") != "Release":
            errs.append("a recorded report must come from a Release build")
    rows = data.get("rows") if isinstance(data.get("rows"), list) else []
    keys = [(r.get("case"), r.get("interaction")) for r in rows if isinstance(r, dict)]
    cases = CASES if record else tuple(sorted({k[0] for k in keys if k[0] in CASES}))
    if not cases:
        errs.append("no rows")
    for c in cases:
        for i in interactions:
            n = keys.count((c, i))
            if n != 1:
                errs.append(f"row {c}/{i} must appear exactly once (found {n})")
    for r in rows:
        if not isinstance(r, dict):
            errs.append("row is not an object")
            continue
        name = f"{r.get('case')}/{r.get('interaction')}"
        if r.get("case") not in CASES or r.get("interaction") not in interactions:
            errs.append(f"unknown row {name}")
            continue
        samples = r.get("samples")
        if not isinstance(samples, int) or samples < 1:
            errs.append(f"{name}: samples must be >= 1")
        rr = r.get("runs")
        if not isinstance(rr, list) or (runs is not None and len(rr) != runs):
            errs.append(f"{name}: needs exactly {runs} runs")
            continue
        p95s = []
        for k, run in enumerate(rr):
            vals = [run.get(x) for x in ("p50_ms", "p95_ms", "max_ms")] if isinstance(run, dict) else []
            if len(vals) != 3 or not all(_num(v) for v in vals) or not (0 <= vals[0] <= vals[1] <= vals[2]):
                errs.append(f"{name}: run {k + 1} needs 0 <= p50 <= p95 <= max")
            else:
                p95s.append(vals[1])
        applies = r.get("interaction") in TARGETED
        if r.get("target_applies") is not applies:
            errs.append(f"{name}: target_applies must be {applies}")
        if p95s and len(p95s) == len(rr):
            med = sorted(p95s)[(len(p95s) - 1) // 2]
            if not _num(r.get("p95_median_ms")) or abs(r["p95_median_ms"] - med) > 1e-6:
                errs.append(f"{name}: p95_median_ms must be the median of the run p95 values ({med})")
            if not _num(r.get("p95_spread_ms")) or abs(r["p95_spread_ms"] - (max(p95s) - min(p95s))) > 1e-6:
                errs.append(f"{name}: p95_spread_ms must be max - min of the run p95 values")
            if applies:
                if r.get("meets_100") is not (med <= TARGET_MS):
                    errs.append(f"{name}: meets_100 disagrees with p95 {med}")
            elif "meets_100" in r:
                errs.append(f"{name}: the 100 ms input target does not apply to this row")
        if isinstance(samples, int) and runs is not None and r.get("effects_verified") != samples * runs:
            errs.append(f"{name}: effects_verified must equal samples x runs ({samples * runs})")
    if any(PERSONAL.search(s) for s in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "interaction_latency_valid.json": (True, True),
    "interaction_latency_missing_row.json": (False, False),
    "interaction_latency_bad_label.json": (False, False),
    "interaction_latency_label_on_core.json": (False, False),
    "interaction_latency_unverified.json": (False, False),
    # MG-547 (schema v2, from the recorded drag-release fix report)
    "interaction_latency_v2_valid.json": (True, True),
    "interaction_latency_v2_missing_store_row.json": (False, False),
    "interaction_latency_v2_bad_store_label.json": (False, False),
    "interaction_latency_v2_no_store_mode.json": (False, False),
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
    print(f"interaction_latency_check: selftest OK cases={2 * len(SELFTEST)}")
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
    print(f"interaction_latency_check: OK rows={len(data.get('rows', []))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
