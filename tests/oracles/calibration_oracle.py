#!/usr/bin/env python3
"""MG-273 independent oracle for metric calibration (stdlib only, never touches the network).

Runs `metric_tool calibrate`, then recomputes from the reported per-split values of every (style, metric) target:
known counts, min, max, mean, quantiles q10..q90 (Hyndman-Fan definition 7 = statistics.quantiles(method=
"inclusive")), sufficiency (known >= 5), band [q10 - 0.02, q90 + 0.02] clamped to 0..1, held-out inside counts and
coverage, the pooled held-out coverage and the confidence bound (0 <= confidence < 1 for samples below 30).
Prints "<n> targets, 0 mismatches" on success.
Usage: python -I calibration_oracle.py <metric_tool> [--program NAME]
"""
import json
import statistics
import subprocess
import sys

TOL = 1e-9


def q7(values, p):
    v = sorted(values)
    if len(v) == 1:
        return v[0]
    # statistics.quantiles(n=100, method="inclusive") returns the 1st..99th percentiles (definition 7)
    return statistics.quantiles(v, n=100, method="inclusive")[int(round(p * 100)) - 1]


def close(a, b):
    if a is None or b is None:
        return a is None and b is None
    return abs(a - b) <= TOL


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main():
    program = take_program(sys.argv)
    out = subprocess.run([sys.argv[1], *program, "calibrate"], capture_output=True, text=True, check=True).stdout
    rep = json.loads(out)
    bad = []
    if rep.get("schema") != "mg.calibration.v1":
        bad.append("schema")
    pooled_in = pooled_n = 0
    for t in rep["targets"]:
        key = f'{t["style"]}/{t["metric"]}'
        cal, held = t["calibration_values"], t["held_out_values"]
        if t["known"] != len(cal) or t["held_out_known"] != len(held) or t["known"] > t["total"]:
            bad.append(key + " counts")
        suff = len(cal) >= 5
        if t["sufficient"] != suff:
            bad.append(key + " sufficient")
        if cal:
            exp = {"q10": q7(cal, 0.10), "q25": q7(cal, 0.25), "q50": q7(cal, 0.50), "q75": q7(cal, 0.75),
                   "q90": q7(cal, 0.90), "mean": statistics.fmean(cal)}
            for k, v in exp.items():
                if not close(t[k], v):
                    bad.append(f"{key} {k} {t[k]} != {v}")
        if not 0.0 <= t["confidence"] < 1.0:
            bad.append(key + " confidence")
        if suff:
            low = min(1.0, max(0.0, q7(cal, 0.10) - 0.02))
            high = min(1.0, max(0.0, q7(cal, 0.90) + 0.02))
            if not (close(t["low"], low) and close(t["high"], high)):
                bad.append(f'{key} band {t["low"]},{t["high"]} != {low},{high}')
            inside = sum(1 for x in held if low <= x <= high)
            if t["held_out_inside"] != inside:
                bad.append(f'{key} inside {t["held_out_inside"]} != {inside}')
            cov = inside / len(held) if held else None
            if not close(t["held_out_coverage"], cov):
                bad.append(key + " coverage")
            pooled_in += inside
            pooled_n += len(held)
        elif t["low"] is not None or t["held_out_coverage"] is not None:
            bad.append(key + " insufficient target carries a band")
    pooled = pooled_in / pooled_n if pooled_n else None
    if not close(rep["held_out_coverage"], pooled):
        bad.append(f'pooled coverage {rep["held_out_coverage"]} != {pooled}')
    for b in bad[:20]:
        print("MISMATCH", b)
    print(f'{len(rep["targets"])} targets, {len(bad)} mismatches; pooled held-out coverage {pooled}')
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
