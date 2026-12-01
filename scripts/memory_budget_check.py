#!/usr/bin/env python3
"""MG-548: validate memory budget reports (schema mg.memory.budget.v1).

Usage: python -I scripts/memory_budget_check.py REPORT [--record | --smoke]
       python -I scripts/memory_budget_check.py --selftest FIXTURE_DIR
  --record  song160, notes100k, notes1m, Release build, >= 40 stored versions; workspace memory retained over the second
            half (floor to floor) below a tenth of one song copy per version, and estimate factor within 0.5..2 for the
            100k and 1M cases (SC-002, SC-004)
  --smoke   any subset of cases (default)
Exit 0 valid ("memory_budget_check: OK rows=<n>"), 1 violations (one "ERROR ..." line each), 2 unreadable.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA = "mg.memory.budget.v1"
CASES = ("song160", "notes100k", "notes1m")
KINDS = ("song_copy", "scene", "workspace_versions", "legacy_history_uncapped", "legacy_history_capped")
META_STR = ("cpu", "os", "compiler", "qt", "build_config", "timestamp_utc")
PERSONAL = re.compile(r"(?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)")


def _int(v):
    return isinstance(v, int) and not isinstance(v, bool)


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


def _slope(ys):
    n = len(ys)
    if n < 2:
        return 0.0
    sx = sum(range(n))
    sy = sum(ys)
    sxx = sum(i * i for i in range(n))
    sxy = sum(i * y for i, y in enumerate(ys))
    return (n * sxy - sx * sy) / (n * sxx - sx * sx)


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
    if record and meta.get("build_config") != "Release":
        errs.append("a recorded report must come from a Release build")
    rows = [r for r in data.get("rows", []) if isinstance(r, dict)] if isinstance(data.get("rows"), list) else []
    keys = [(r.get("case"), r.get("kind")) for r in rows]
    cases = CASES if record else tuple(sorted({k[0] for k in keys if k[0] in CASES}))
    if not cases:
        errs.append("no rows")
    for c in cases:
        for k in KINDS:
            if keys.count((c, k)) != 1:
                errs.append(f"row {c}/{k} must appear exactly once")
    if "song160" in cases and keys.count(("song160", "render_audio")) != 1:
        errs.append("row song160/render_audio must appear exactly once")
    copy = {r.get("case"): r for r in rows if r.get("kind") == "song_copy"}
    for r in rows:
        name = f"{r.get('case')}/{r.get('kind')}"
        kind = r.get("kind")
        if r.get("case") not in CASES or kind not in KINDS + ("render_audio",):
            errs.append(f"unknown row {name}")
            continue
        if kind == "song_copy":
            if not all(_int(r.get(x)) and r[x] > 0 for x in ("notes", "estimate_bytes", "measured_bytes")):
                errs.append(f"{name}: notes, estimate_bytes and measured_bytes must be positive integers")
            elif not _num(r.get("factor")) or abs(r["factor"] - round(r["measured_bytes"] / r["estimate_bytes"], 4)) > 1e-3:
                errs.append(f"{name}: factor must be measured / estimate")
            elif record and r["case"] != "song160" and not 0.5 <= r["factor"] <= 2.0:
                errs.append(f"{name}: estimate not within a factor of 2 of the measured copy ({r['factor']})")
        elif kind == "scene":
            if not _int(r.get("measured_bytes")):
                errs.append(f"{name}: measured_bytes must be an integer")
        elif kind == "workspace_versions":
            pb = r.get("private_bytes")
            v = r.get("versions")
            if not _int(v) or v < 12 or not isinstance(pb, list) or len(pb) != v or not all(_int(x) for x in pb):
                errs.append(f"{name}: versions >= 12 and one private_bytes value per version")
                continue
            if record and v < 40:
                errs.append(f"{name}: a recorded report needs at least 40 stored versions")
            sl = _slope(pb[len(pb) // 2:])
            if not _num(r.get("slope_bytes_per_version")) or abs(r["slope_bytes_per_version"] - sl) > max(1.0, abs(sl) * 1e-6):
                errs.append(f"{name}: slope_bytes_per_version must be the least-squares slope of the second half ({sl:.1f})")
            cb = r.get("copy_bytes")
            half = len(pb) // 2
            retained = min(pb[half:]) - min(pb[:half])
            limit = (len(pb) - half) * (cb if _int(cb) else 0) / 10.0
            if not _int(cb) or (r.get("case") in copy and cb != copy[r["case"]].get("measured_bytes")):
                errs.append(f"{name}: copy_bytes must equal the song_copy measured_bytes")
            elif r.get("retained_growth_bytes") != retained:
                errs.append(f"{name}: retained_growth_bytes must be min(second half) - min(first half) ({retained})")
            elif r.get("peak_growth_bytes") != max(pb) - pb[0]:
                errs.append(f"{name}: peak_growth_bytes must be max - first private_bytes")
            elif r.get("retained_ok") is not (retained < limit):
                errs.append(f"{name}: retained_ok disagrees with retained growth and the limit")
            elif record and not r["retained_ok"]:
                errs.append(f"{name}: memory is retained per version ({retained} B over the second half)")
        elif kind in ("legacy_history_uncapped", "legacy_history_capped"):
            pb = r.get("private_bytes")
            e = r.get("edits")
            if not _int(e) or e < 5 or not isinstance(pb, list) or len(pb) != e or not all(_int(x) for x in pb):
                errs.append(f"{name}: edits >= 5 and one private_bytes value per edit")
                continue
            if not _int(r.get("history_bytes")) or r.get("growth_bytes") != pb[-1] - pb[0]:
                errs.append(f"{name}: history_bytes integer and growth_bytes = last - first private_bytes")
            if kind == "legacy_history_capped":
                if not all(_int(r.get(x)) for x in ("cap_bytes", "history_bytes_max", "cap_violations")):
                    errs.append(f"{name}: cap_bytes, history_bytes_max and cap_violations required")
                elif r["cap_violations"] != 0 or r["history_bytes_max"] > r["cap_bytes"]:
                    errs.append(f"{name}: the history exceeded its cap")
        elif kind == "render_audio":
            if not all(_num(r.get(x)) for x in ("seconds", "bytes_per_minute")) or not all(
                    _int(r.get(x)) for x in ("buffer_bytes", "cache_cap_bytes", "cache_refused")):
                errs.append(f"{name}: seconds, buffer_bytes, bytes_per_minute, cache_cap_bytes, cache_refused required")
            elif r["buffer_bytes"] > r["cache_cap_bytes"] and r["cache_refused"] < 1:
                errs.append(f"{name}: a render larger than the cache cap must be refused")
    if any(PERSONAL.search(s) for s in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {
    "memory_budget_valid.json": (True, True),
    "memory_budget_cap_violated.json": (False, False),
    "memory_budget_bad_slope.json": (False, False),
    "memory_budget_missing_row.json": (False, False),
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
    print(f"memory_budget_check: selftest OK cases={2 * len(SELFTEST)}")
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
    print(f"memory_budget_check: OK rows={len(data.get('rows', []))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
