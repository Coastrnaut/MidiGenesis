"""MG-666 governance.r6_stats_parity: the Python statistics module scripts/experiments/stats.py equals the shipped C++ reference
(include/midigenesis/analysis/paired_stats.h, run through `mg_core_tests r6_stats_parity write`) on the shared parity
vectors, reproduces the published worked examples, and a planted perturbation is reported.

Round 7 (MG-898..MG-902, the stats.py port to C++ in include/midigenesis/analysis/experiment_stats.h): with
--studio-core, the `studio stats ...` commands are compared with stats.py too (registered constants, validated method ids,
tolerances), and the oracle pins under tests/r6/stats/r7/pins must still equal stats.py (make_pins.py check mode).

Usage: python -I test_stats_parity.py --core-tests <mg_core_tests executable> [--studio-core <midigenesis_studio_core>]"""
import argparse
import json
import math
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))
import stats as S  # noqa: E402

FIX = HERE / "fixtures"
TOL = 1e-12


def close(a, b, tol=TOL):
    if a is None or b is None:
        return a is None and b is None
    if isinstance(a, bool) or isinstance(b, bool):
        return a == b
    return abs(a - b) <= tol * max(1.0, abs(a), abs(b))


def python_results(vectors):
    b = vectors["bootstrap"]
    out = {"vectors": [], "holm_families": []}
    for v in vectors["vectors"]:
        d = v["diffs"]
        w = S.wilcoxon_signed_rank(d)
        br = S.bootstrap_rank_biserial(d, b["resamples"], b["seed"], b["level"])
        out["vectors"].append({
            "id": v["id"],
            "wilcoxon": {k: w[k] for k in ("pairs", "zeros", "n", "w_plus", "w_minus", "p_two_sided", "exact", "ties",
                                           "min_attainable_p")},
            "rank_biserial": S.rank_biserial(w),
            "quantile7": [None if not d else S.quantile7(d, p) for p in vectors["quantile_p"]],
            "mean": None if not d else S.mean(d),
            "bootstrap_rank_biserial": {k: br[k] for k in ("estimate", "low", "high", "resamples", "degenerate")},
        })
    for f in vectors["holm_families"]:
        rows = S.holm([(c[0], c[1]) for c in f["cells"]], f["alpha"])
        out["holm_families"].append({"id": f["id"], "cells": [
            {"id": r["id"], "p": r["p"], "run": r["run"], "adjusted_p": r["adjusted_p"], "rejected": r["rejected"]}
            for r in rows]})
    return out


def compare(cpp, py):
    """List of mismatch descriptions (empty = parity)."""
    bad = []

    def walk(path, a, b):
        if isinstance(a, dict) and isinstance(b, dict):
            for k in sorted(set(a) | set(b)):
                if k == "schema":
                    continue
                if k not in a or k not in b:
                    bad.append(f"{path}.{k}: present on one side only")
                else:
                    walk(f"{path}.{k}", a[k], b[k])
        elif isinstance(a, list) and isinstance(b, list):
            if len(a) != len(b):
                bad.append(f"{path}: length {len(a)} != {len(b)}")
            for i, (x, y) in enumerate(zip(a, b)):
                walk(f"{path}[{i}]", x, y)
        elif isinstance(a, str) or isinstance(b, str):
            if a != b:
                bad.append(f"{path}: {a!r} != {b!r}")
        elif not close(a, b):
            bad.append(f"{path}: C++ {a!r} != Python {b!r}")

    walk("", cpp, py)
    return bad


def published_checks():
    """Python package against the published worked examples (same file as core.r6_stats_parity_reference)."""
    pub = json.loads((FIX / "published_examples.json").read_text(encoding="utf-8"))
    bad, n = [], 0
    for w in pub["wilcoxon"]:
        d = [a - b for a, b in zip(w["x"], w["y"])]
        r = S.wilcoxon_signed_rank(d)
        n += 2
        if abs(r["w_plus"] - w["w_plus"]) > 1e-9:
            bad.append(f"{w['id']} V {r['w_plus']}")
        if abs(r["p_greater"] - w["p_greater"]) > w["tolerance"]:
            bad.append(f"{w['id']} p_greater {r['p_greater']}")
    cv = pub["wilcoxon_critical_values"]
    for alpha, t in cv["one_sided"]:
        lo = lambda tt: S.wilcoxon_signed_rank([-(k + 1) if not _in(k + 1, tt, cv["n"]) else (k + 1)
                                                for k in range(cv["n"])])["p_less"]
        n += 2
        if not (lo(t) <= alpha + 1e-15 and lo(t + 1) > alpha):
            bad.append(f"critical value {t} at {alpha}: tails {lo(t)} {lo(t + 1)}")
    h = pub["holm"]
    rows = S.holm([(f"H{i + 1}", p) for i, p in enumerate(h["p"])], h["alpha"])
    for r, rej in zip(rows, h["rejected"]):
        n += 1
        if r["rejected"] != rej:
            bad.append(f"holm {r['id']} rejected {r['rejected']}")
    q = pub["quantile7"]
    for p, e in zip(q["p"], q["expected"]):
        n += 1
        if abs(S.quantile7(q["values"], p) - e) > q["tolerance"]:
            bad.append(f"quantile7 {p}")
    wl = pub["wilson"]
    for k, nn, lo_, hi_ in wl["cases"]:
        n += 2
        a, b = S.wilson(k, nn)
        if abs(a - lo_) > wl["tolerance"] or abs(b - hi_) > wl["tolerance"]:
            bad.append(f"wilson {k}/{nn}: {a:.4f}-{b:.4f}")
    return bad, n


def _in(rank, t, n):
    """Greedy sign choice (largest ranks first) so that the positive ranks sum to t (as the C++ reference does)."""
    chosen, remaining = set(), t
    for r in range(n, 0, -1):
        if r <= remaining:
            chosen.add(r)
            remaining -= r
    return rank in chosen


def studio(exe, *words):
    """Run one studio command with --json and return its envelope."""
    proc = subprocess.run([str(Path(exe).resolve()), "studio", *words, "--json"], capture_output=True, text=True, timeout=240,
                          env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    try:
        return proc.returncode, json.loads(proc.stdout)
    except json.JSONDecodeError:
        return proc.returncode, {"stdout": proc.stdout, "stderr": proc.stderr}


def r7_checks(exe):
    """MG-898: `studio stats describe` equals the stats.py constants, method ids and tolerances; pins equal stats.py."""
    bad, n = [], 0
    pins = subprocess.run([sys.executable, "-I", str(ROOT / "tests" / "r6" / "stats" / "r7" / "make_pins.py")],
                          capture_output=True, text=True, timeout=600)
    if pins.returncode != 0:
        bad.append("pins: " + (pins.stdout + pins.stderr).strip())
    code, env = studio(exe, "stats", "describe")
    res = env.get("result") or {}
    if code != 0 or not env.get("ok"):
        return bad + [f"stats describe exited {code}: {env}"], n
    def constant_bad(constants):
        return [f"constant {k}: C++ {v!r} != stats.py {getattr(S, k, None)!r}" for k, v in constants.items()
                if not hasattr(S, k) or getattr(S, k) != v or type(getattr(S, k)) is not type(v)]

    constants = res.get("constants", {})
    n += len(constants)
    bad += constant_bad(constants)
    if len(constants) < 21 or len(constant_bad({**constants, "BOOTSTRAP_SEED": S.BOOTSTRAP_SEED + 1})) != 1:
        bad.append("planted constant change not reported exactly once (or fewer than 21 constants)")
    n += 2
    if res.get("validated_methods") != dict(S.VALIDATED_METHODS):
        bad.append("validated_methods differ from stats.VALIDATED_METHODS")
    if res.get("tolerance") != S.TOLERANCE:
        bad.append(f"tolerance {res.get('tolerance')} != {S.TOLERANCE}")
    return bad, n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--core-tests", required=True)
    ap.add_argument("--studio-core")
    a = ap.parse_args()
    vectors = json.loads((FIX / "parity_vectors.json").read_text(encoding="utf-8"))
    failures = []
    with tempfile.TemporaryDirectory(prefix="mg666-parity-") as tmp:
        out = Path(tmp) / "cpp.json"
        proc = subprocess.run([str(Path(a.core_tests).resolve()), "r6_stats_parity", "write", str(FIX / "parity_vectors.json"), str(out)],
                              capture_output=True, text=True, timeout=240)
        if proc.returncode != 0:
            print(proc.stdout + proc.stderr)
            print(f"error: r6_stats_parity write exited {proc.returncode}")
            if "no test program named 'r6_stats_parity'" in proc.stderr:
                print(f"error: {a.core_tests} was built before MG-666 added r6_stats_parity; rebuild mg_core_tests "
                      "(cmake --build --preset windows-msvc-release --target mg_core_tests)")
            return 1
        cpp = json.loads(out.read_text(encoding="utf-8"))
    py = python_results(vectors)
    mism = compare({k: cpp[k] for k in ("vectors", "holm_families")}, py)
    failures += [f"parity {m}" for m in mism]
    values = sum(1 for _ in _leaves(py))
    # planted perturbation must be reported
    planted = json.loads(json.dumps(py))
    planted["vectors"][1]["wilcoxon"]["p_two_sided"] += 1e-9
    planted["holm_families"][0]["cells"][2]["adjusted_p"] = 0.07
    caught = compare({k: cpp[k] for k in ("vectors", "holm_families")}, planted)
    if len(caught) != 2:
        failures.append(f"planted perturbation not reported exactly twice: {caught}")
    pub_bad, pub_n = published_checks()
    failures += [f"published {b}" for b in pub_bad]
    r7_note = ""
    if a.studio_core:
        r7_bad, r7_n = r7_checks(a.studio_core)
        failures += [f"r7 {b}" for b in r7_bad]
        r7_note = f", {r7_n} studio stats values equal to stats.py"
    for f in failures:
        print("error:", f)
    if failures:
        return 1
    print(f"r6_stats_parity: OK ({values} values equal to paired_stats.h, {pub_n} published values, planted "
          f"perturbations reported{r7_note})")
    return 0


def _leaves(x):
    if isinstance(x, dict):
        for v in x.values():
            yield from _leaves(v)
    elif isinstance(x, list):
        for v in x:
            yield from _leaves(v)
    else:
        yield x


if __name__ == "__main__":
    sys.exit(main())
