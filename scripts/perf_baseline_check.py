#!/usr/bin/env python3
"""MG-542: validate studio performance baseline reports (schema mg.studio.baseline.v1).

Usage: python -I scripts/perf_baseline_check.py REPORT [REPORT ...] [--baseline | --smoke]
  --baseline  a recorded baseline: build_config must be Release and every journey needs reps >= 10
  --smoke     a CTest smoke report: any configuration, reps >= 1 (default)
Exit 0 valid ("perf_baseline_check: OK n=<reports>"), 1 violations (one "ERROR <file>: <reason>" line each),
2 unreadable file. Offline; reads only the given files.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SCHEMA = "mg.studio.baseline.v1"
JOURNEYS = ("paint", "edit", "save", "open", "generate", "playback")
META_STR = ("cpu", "os", "compiler", "qt", "build_config", "platform", "revision", "timestamp_utc")
HASH = re.compile(r"^[0-9a-f]{64}$")
TIMESTAMP = re.compile(r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z$")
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


def _num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool)


def check_report(data, baseline):
    errs = []
    if not isinstance(data, dict):
        return ["report is not a JSON object"]
    if data.get("schema") != SCHEMA:
        errs.append(f"schema must be {SCHEMA}")
    meta = data.get("metadata")
    if not isinstance(meta, dict):
        errs.append("metadata missing")
        meta = {}
    for key in META_STR:
        if not isinstance(meta.get(key), str) or not meta.get(key).strip():
            errs.append(f"metadata.{key} missing or empty")
    if isinstance(meta.get("revision"), str) and " " in meta["revision"]:
        errs.append("metadata.revision contains spaces")
    if isinstance(meta.get("timestamp_utc"), str) and not TIMESTAMP.match(meta["timestamp_utc"]):
        errs.append("metadata.timestamp_utc is not YYYY-MM-DDTHH:MM:SSZ")
    if not isinstance(meta.get("logical_processors"), int) or meta.get("logical_processors", 0) < 1:
        errs.append("metadata.logical_processors must be >= 1")
    if not isinstance(meta.get("physical_memory_bytes"), int) or meta.get("physical_memory_bytes", 0) <= 0:
        errs.append("metadata.physical_memory_bytes must be > 0")
    for key in ("load_before", "load_after"):
        v = meta.get(key)
        if not _num(v) or not 0.0 <= v <= 1.0:
            errs.append(f"metadata.{key} must be a number in 0..1")
    if not isinstance(meta.get("loaded_host"), bool):
        errs.append("metadata.loaded_host must be a boolean")
    elif _num(meta.get("load_before")) and _num(meta.get("load_after")):
        expect = meta["load_before"] > 0.5 or meta["load_after"] > 0.5
        if meta["loaded_host"] != expect:
            errs.append("metadata.loaded_host disagrees with the load samples (threshold 0.5)")
    if baseline and meta.get("build_config") != "Release":
        errs.append("a baseline must come from a Release build")

    journeys = data.get("journeys")
    if not isinstance(journeys, list):
        errs.append("journeys missing")
        journeys = []
    names = [j.get("name") for j in journeys if isinstance(j, dict)]
    for name in JOURNEYS:
        if names.count(name) != 1:
            errs.append(f"journey {name} must appear exactly once (found {names.count(name)})")
    for name in names:
        if name not in JOURNEYS:
            errs.append(f"unknown journey {name!r}")
    for j in journeys:
        if not isinstance(j, dict):
            errs.append("journey entry is not an object")
            continue
        n = j.get("name", "?")
        if not isinstance(j.get("description"), str) or not j["description"].strip():
            errs.append(f"journey {n}: description missing")
        if j.get("status") != "ok":
            errs.append(f"journey {n}: status {j.get('status')!r}: {j.get('error', 'no error text')}")
            continue
        reps = j.get("reps")
        need = 10 if baseline else 1
        if not isinstance(reps, int) or reps < need:
            errs.append(f"journey {n}: reps must be >= {need}")
        if not isinstance(j.get("warmup"), int) or j["warmup"] < 0:
            errs.append(f"journey {n}: warmup must be >= 0")
        stats = [j.get(k) for k in ("p50_ms", "p95_ms", "max_ms", "mean_ms")]
        if not all(_num(s) for s in stats):
            errs.append(f"journey {n}: p50_ms, p95_ms, max_ms, mean_ms must be numbers")
        else:
            p50, p95, mx, mean = stats
            if not (0 <= p50 <= p95 <= mx):
                errs.append(f"journey {n}: requires 0 <= p50 <= p95 <= max ({p50}, {p95}, {mx})")
            if mean > mx or mean < 0:
                errs.append(f"journey {n}: mean must lie in 0..max")
        for k in ("peak_working_set_bytes", "peak_private_bytes"):
            if not isinstance(j.get(k), int) or j[k] <= 0:
                errs.append(f"journey {n}: {k} must be a positive integer")
        if not isinstance(j.get("output_hash"), str) or not HASH.match(j["output_hash"]):
            errs.append(f"journey {n}: output_hash must be 64 lowercase hex characters")

    if any(PERSONAL.search(s) for s in _strings(data)):
        errs.append("report contains a personal path or e-mail address")
    return errs


SELFTEST = {  # fixture -> (accepted as smoke, accepted as baseline)
    "baseline_valid.json": (True, True),
    "baseline_debug.json": (True, False),
    "baseline_missing_journey.json": (False, False),
    "baseline_bad_stats.json": (False, False),
    "baseline_missing_metadata.json": (False, False),
}
# Built at run time from the valid fixture so no tracked file holds a profile-like path.
PERSONAL_CASE = ("C" + ":" + "\\" + "Users" + "\\" + "someone" + "\\" + "cpu")


def selftest(directory):
    bad = 0
    for name, (smoke_ok, base_ok) in SELFTEST.items():
        data = json.loads((Path(directory) / name).read_text(encoding="utf-8"))
        for baseline, expect in ((False, smoke_ok), (True, base_ok)):
            got = not check_report(data, baseline)
            if got != expect:
                bad += 1
                print(f"ERROR selftest {name} ({'baseline' if baseline else 'smoke'}): accepted={got}, expected {expect}")
    personal = json.loads((Path(directory) / "baseline_valid.json").read_text(encoding="utf-8"))
    personal["metadata"]["cpu"] = PERSONAL_CASE
    for baseline in (False, True):
        if not check_report(personal, baseline):
            bad += 1
            print("ERROR selftest personal path accepted")
    if bad:
        return 1
    print(f"perf_baseline_check: selftest OK cases={2 * len(SELFTEST) + 2}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("reports", nargs="*")
    ap.add_argument("--selftest", metavar="FIXTURE_DIR")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--baseline", action="store_true")
    mode.add_argument("--smoke", action="store_true")
    args = ap.parse_args(argv)
    if args.selftest:
        return selftest(args.selftest)
    if not args.reports:
        ap.error("no report given")
    failed = False
    for path in args.reports:
        try:
            data = json.loads(Path(path).read_text(encoding="utf-8"))
        except (OSError, ValueError) as e:
            print(f"ERROR {Path(path).name}: unreadable ({e.__class__.__name__})")
            return 2
        for err in check_report(data, args.baseline):
            print(f"ERROR {Path(path).name}: {err}")
            failed = True
    if failed:
        return 1
    print(f"perf_baseline_check: OK n={len(args.reports)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
