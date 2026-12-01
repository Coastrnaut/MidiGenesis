#!/usr/bin/env python3
"""MG-546: validate workspace-scale reports (schema mg.workspace.scale.v1).

Usage: python -I scripts/workspace_scale_check.py REPORT [--record | --smoke]
       python -I scripts/workspace_scale_check.py --selftest FIXTURE_DIR
  --record  sizes 1000 and 5000, Release build
  --smoke   any sizes (default)
Checks: every plan indexed; per size counts follow the build formula, pruning identical, every version verified, WAL
0 bytes after the TRUNCATE fold (unless the fold reported busy), memory_ratio_ok consistent with memory_ratio <= 1.25.
Exit 0 valid ("workspace_scale_check: OK sizes=<n> plans=<m>"), 1 violations ("ERROR ..."), 2 unreadable.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA = "mg.workspace.scale.v1"
META_STR = ("cpu", "os", "compiler", "qt", "sqlite", "build_config", "timestamp_utc")
PERSONAL = re.compile(r"(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)")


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


def expected_counts(n):
    return {"revisions": n + 1, "sessions": (n + 49) // 50, "tasks": n, "candidates": n, "proposals": n // 10,
            "decisions": n // 10}


def check_report(data, record):
    errs = []
    if not isinstance(data, dict) or data.get("schema") != SCHEMA:
        return [f"schema must be {SCHEMA}"]
    meta = data.get("metadata") if isinstance(data.get("metadata"), dict) else {}
    for k in META_STR:
        if not isinstance(meta.get(k), str) or not meta[k].strip():
            errs.append(f"metadata.{k} missing")
    if record and meta.get("build_config") != "Release":
        errs.append("a recorded report must come from a Release build")
    sizes = data.get("sizes") if isinstance(data.get("sizes"), list) else []
    versions = [s.get("versions") for s in sizes if isinstance(s, dict)]
    if record and versions != [1000, 5000]:
        errs.append("a recorded report needs sizes 1000 and 5000")
    if not sizes:
        errs.append("no sizes")
    for s in sizes:
        n = s.get("versions")
        if not isinstance(n, int) or n < 1:
            errs.append("size without versions")
            continue
        counts = s.get("counts") if isinstance(s.get("counts"), dict) else {}
        for table, want in expected_counts(n).items():
            if counts.get(table) != want:
                errs.append(f"size {n}: {table} count {counts.get(table)} != {want}")
        pr = s.get("pruning") if isinstance(s.get("pruning"), dict) else {}
        if pr.get("identical") is not True:
            errs.append(f"size {n}: history changed across reopen, fold and maintenance")
        if pr.get("versions_verified") != n + 1:
            errs.append(f"size {n}: versions_verified {pr.get('versions_verified')} != {n + 1}")
        if s.get("fold_busy") is not True and s.get("wal_after_truncate_bytes") != 0:
            errs.append(f"size {n}: write-ahead log not empty after the TRUNCATE fold")
        if not isinstance(s.get("peak_working_set_bytes"), int) or s["peak_working_set_bytes"] <= 0:
            errs.append(f"size {n}: peak_working_set_bytes missing")
        for lk in s.get("lookups", []):
            vals = [lk.get(k) for k in ("p50_ms", "p95_ms", "max_ms")]
            if not all(isinstance(v, (int, float)) for v in vals) or not (0 <= vals[0] <= vals[1] <= vals[2]):
                errs.append(f"size {n}: lookup {lk.get('name')} needs 0 <= p50 <= p95 <= max")
        if not s.get("wal_samples"):
            errs.append(f"size {n}: no write-ahead log samples")
    plans = data.get("plans") if isinstance(data.get("plans"), list) else []
    if not plans:
        errs.append("no query plans")
    for p in plans:
        if p.get("indexed") is not True:
            errs.append(f"plan {p.get('name')} is not indexed: {p.get('lines')}")
        for line in p.get("lines", []):
            if "TEMP B-TREE" in str(line) and p.get("kind") != "bounded":
                errs.append(f"plan {p.get('name')} sorts through a temporary B-tree")
    ratio = data.get("memory_ratio")
    if not isinstance(ratio, (int, float)):
        errs.append("memory_ratio missing")
    elif data.get("memory_ratio_ok") is not (ratio <= 1.25):
        errs.append("memory_ratio_ok disagrees with memory_ratio")
    if any(PERSONAL.search(x) for x in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "workspace_scale_valid.json": (True, True),
    "workspace_scale_scan.json": (False, False),
    "workspace_scale_pruned.json": (False, False),
    "workspace_scale_wal.json": (False, False),
    "workspace_scale_ratio.json": (False, False),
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
    print(f"workspace_scale_check: selftest OK cases={2 * len(SELFTEST)}")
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
    print(f"workspace_scale_check: OK sizes={len(data.get('sizes', []))} plans={len(data.get('plans', []))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
