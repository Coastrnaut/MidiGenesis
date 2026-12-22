"""MG-666 governance.r6_stats_parity: the Python statistics module scripts/experiments/stats.py equals the shipped C++ reference
(include/midigenesis/analysis/paired_stats.h, run through `mg_core_tests r6_stats_parity write`) on the shared parity
vectors, reproduces the published worked examples, and a planted perturbation is reported.

Round 7 (MG-898..MG-902, the stats.py port to C++ in include/midigenesis/analysis/experiment_stats.h): with
--studio-core, the `studio stats ...` commands are compared with stats.py too (registered constants, validated method ids,
tolerances), and the oracle pins under tests/r6/stats/r7/pins must still equal stats.py (make_pins.py check mode).

Usage: python -I test_stats_parity.py --core-tests <mg_core_tests executable> [--studio-core <midigenesis_studio_core>]"""
import argparse
import contextlib
import copy
import io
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
    proc = subprocess.run([str(Path(exe).resolve()), "studio", *words, "--json"], capture_output=True, text=True, encoding="utf-8", timeout=240,
                          env={**os.environ, "QT_QPA_PLATFORM": "offscreen"})
    try:
        return proc.returncode, json.loads(proc.stdout)
    except json.JSONDecodeError:
        return proc.returncode, {"stdout": proc.stdout, "stderr": proc.stderr}


DATA_ROUTED = []


def stats_call(exe, cmd, a):
    """Inline --params first; params outside the catalog schema subset (null or non-numeric entries, integer kappa
    labels) are refused there with exit 2 and are then given as a --data file, which is merged after validation."""
    code, env = studio(exe, "stats", cmd, "--params", json.dumps(a))
    if code != 2:
        return code, env
    with tempfile.TemporaryDirectory() as tmp:
        f = Path(tmp) / "params.json"
        f.write_text(json.dumps(a), encoding="utf-8")
        code, env = studio(exe, "stats", cmd, "--data", str(f))
    DATA_ROUTED.append(cmd)
    return code, env


def r7_checks(exe):
    """MG-898: `studio stats describe` equals the stats.py constants, method ids and tolerances; pins equal stats.py."""
    bad, n = [], 0
    # The three make_pins runs share this process, so its power table (about 15 s of simulation) is computed once
    # instead of three times; on loaded CI runners the three subprocesses took this test past its timeout.
    sys.path.insert(0, str(ROOT / "tests" / "r6" / "stats" / "r7"))
    import make_pins  # noqa: E402  (imports only stats.py)

    def run_make_pins(*argv):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = make_pins.main(list(argv))
        return code, out.getvalue()

    code, text = run_make_pins()
    if code != 0:
        bad.append("pins: " + text.strip())
    for line in text.splitlines():  # chore C42: another math runtime is said aloud, never hidden
        if line.startswith("CRT differs from pins:"):
            print(line)
    # chore C42 planted cases: a forged runtime takes the cross-runtime path; the comparator's own planted cases.
    code, text = run_make_pins("--crt", "ucrtbase 0.0.0.0")
    if code != 0 or "CRT differs from pins: ucrtbase 0.0.0.0 vs " not in text:
        bad.append("pins: a forged runtime did not take the cross-runtime path: " + text.strip())
    code, text = run_make_pins("--self-test")
    if code != 0:
        bad.append("pins: " + text.strip())
    n += 3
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


# ---- MG-899: `studio stats paired` against stats.py, field by field ----
def clean(x):
    """The command's JSON view of a stats.py value: tuples as lists, nan and infinities as None."""
    if isinstance(x, dict):
        return {k: clean(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [clean(v) for v in x]
    if isinstance(x, float) and not math.isfinite(x):
        return None
    return x


def paired_expected(a):
    """What `studio stats paired` must return for params a, assembled from stats.py (contracts/stats-paired.md)."""
    clusters = a.get("clusters")
    diffs = [x for c in clusters for x in c] if clusters is not None else a["diffs"]
    test, alt = a.get("test", "wilcoxon"), a.get("alternative", "two-sided")
    zm = a.get("zero_method", "drop" if test == "sign" else "wilcox")
    d = S._finite(diffs)
    if test == "wilcoxon":
        t, method = S.wilcoxon_signed_rank(diffs, zm), "wilcoxon_signed_rank_exact"
    elif test == "sign":
        t, method = S.sign_test(diffs, zm), "sign_test"
    else:
        t, method = S.permutation_test(diffs, seed=a.get("seed", S.MULTIVERSE_SEED)), "permutation_test"
    zeros = sum(1 for x in d if x == 0.0)
    r = {"schema": "mg.stats.paired/1", "test": test, "alternative": alt, "method": method, "test_result": t, "n": t["n"],
         "pairs": len(d), "zeros": zeros, "p_two_sided": t["p_two_sided"],
         "p_greater": None if test == "permutation" else t["p_greater"], "p_less": None if test == "permutation" else t["p_less"],
         "estimable": bool(d) and zeros < len(d)}
    r["p"] = {"two-sided": r["p_two_sided"], "greater": r["p_greater"], "less": r["p_less"]}[alt]
    if test != "permutation":
        r["zero_method"] = zm
    if not d:
        r["reason"] = "no units"
    elif zeros == len(d):
        r["reason"] = "no non-zero differences"
    # MG-1919: rank-biserial r over the non-zero differences; Pratt gets its own key; None when W+ + W- = 0
    pratt = zm == "pratt" and test != "permutation"
    sr = S._signed_ranks(d, "pratt" if pratt else "wilcox")
    r["rank_biserial_pratt" if pratt else "rank_biserial"] = S.rank_biserial(sr) if sr["w_plus"] + sr["w_minus"] > 0 else None
    res, seed, level = a.get("resamples", S.BOOTSTRAP_RESAMPLES), a.get("seed", S.BOOTSTRAP_SEED), a.get("level", 0.95)
    if a.get("hl"):
        r["hl"] = (S.hodges_lehmann(None, clusters=clusters, resamples=res, seed=seed, level=level) if clusters is not None
                   else S.hodges_lehmann(diffs, resamples=res, seed=seed, level=level))
    if "mde_power" in a:
        n, target, alpha, reps = len(d), a["mde_power"], a.get("alpha", 0.05), a.get("reps", S.POWER_REPS)
        v = S.mde(lambda e: S.power_wilcoxon(n, e, alpha, reps, S.POWER_SEED)["power"], target, 0.0, 5.0, 0.005)
        r["mde"] = {"reached": v is not None, "value": 5.0 if v is None else v, "n": n, "target": target, "alpha": alpha,
                    "reps": reps, "seed": S.POWER_SEED, "bound": 5.0, "tol": 0.005,
                    "test": "wilcoxon_signed_rank (one-sided, p_greater)",
                    "note": None if v is not None else f"power {target:g} not reached for d <= 5 at n = {n}; the value is the search bound"}
    if "tost_margin" in a:
        r["tost"] = S.tost_paired(diffs, a["tost_margin"])
    over = {}
    for key, name, reg in (("resamples", "BOOTSTRAP_RESAMPLES", S.BOOTSTRAP_RESAMPLES),
                           ("seed", "MULTIVERSE_SEED" if test == "permutation" else "BOOTSTRAP_SEED", S.BOOTSTRAP_SEED),
                           ("reps", "POWER_REPS", S.POWER_REPS)):
        if key in a and a[key] != reg:
            over[name] = {"registered": reg, "given": a[key]}
    if over:
        r["overrides"] = over
    return clean(r)


def exact_diff(path, got, want, out):
    """Exact comparison: same keys, same JSON types (bool, int, float apart), same float values."""
    if isinstance(want, dict) and isinstance(got, dict):
        for k in sorted(set(want) | set(got)):
            if k not in want or k not in got:
                out.append(f"{path}.{k}: present on one side only")
            else:
                exact_diff(f"{path}.{k}", got[k], want[k], out)
    elif isinstance(want, list) and isinstance(got, list) and len(want) == len(got):
        for i, (g, w) in enumerate(zip(got, want)):
            exact_diff(f"{path}[{i}]", g, w, out)
    elif type(got) is not type(want) or got != want:
        out.append(f"{path}: C++ {got!r} != stats.py {want!r}")


def paired_cases():
    """(name, params) for every reference case of the five paired methods plus synthetic cases (no registered input)."""
    ref = ROOT / "tests" / "r6" / "stats" / "reference"
    cases = []
    for mid, extra in (("wilcoxon_signed_rank_exact", {}), ("sign_test", {"test": "sign"}),
                       ("permutation_test", {"test": "permutation"}), ("hodges_lehmann", {"hl": True, "resamples": 2000}),
                       ("tost", {})):
        doc = json.loads((ref / f"{mid}.json").read_text(encoding="utf-8"))
        for c in doc["cases"]:
            a = {"diffs": c["args"]["diffs"], **extra}
            if "margin" in c["args"]:
                a["tost_margin"] = c["args"]["margin"]
            cases.append((f"{mid}/{c['name']}", a))
    rng = S.RandomStream(899)
    big = [round(rng.uniform() * 2.0 - 0.7, 3) for _ in range(310)]
    flips20 = [((-1) ** i) * (0.25 + 0.5 * i) + 0.3 for i in range(20)]
    ties = [0.5, -0.5, 0.5, 0.0, 1.0, -1.0, 1.0, 0.0, 0.25, 2.0, -0.25, 0.5]
    cases += [
        ("synthetic/ties_zeros_hl_default", {"diffs": ties, "hl": True}),
        ("synthetic/pratt", {"diffs": ties, "zero_method": "pratt", "alternative": "greater"}),
        ("synthetic/sign_pratt_less", {"diffs": ties, "test": "sign", "zero_method": "pratt", "alternative": "less"}),
        ("synthetic/normal_approx_310", {"diffs": big}),
        ("synthetic/permutation_sampled_20", {"diffs": flips20, "test": "permutation"}),
        ("synthetic/permutation_seed", {"diffs": flips20, "test": "permutation", "seed": 7}),
        ("synthetic/clusters_hl", {"clusters": [[0.2, 0.5, -0.1], [1.0, 0.0], [], [0.3, 0.7, 0.9, -0.2]], "hl": True,
                                   "resamples": 1500, "seed": 11, "level": 0.9}),
        ("synthetic/mde_tost", {"diffs": ties, "mde_power": 0.8, "reps": 200, "tost_margin": 1.5}),
        ("synthetic/mde_not_reached", {"diffs": [0.3, -0.2], "mde_power": 0.8, "reps": 50}),
        ("synthetic/tost_int_margin", {"diffs": big[:40], "tost_margin": 1}),
        ("synthetic/empty", {"diffs": [], "hl": True, "tost_margin": 0.5}),
        ("synthetic/all_zero", {"diffs": [0, 0.0, 0], "hl": True, "resamples": 300}),
        ("synthetic/non_finite_and_bool", {"diffs": [0.4, None, "x", True, -0.3, 0.8]}),
    ]
    return cases


def paired_checks(exe):
    bad, n = [], 0
    for name, a in paired_cases():
        code, env = stats_call(exe, "paired", a)
        if code != 0 or not env.get("ok"):
            bad.append(f"{name}: exit {code} {env.get('error')}")
            continue
        want, diffs = paired_expected(a), []
        exact_diff(name, env["result"], want, diffs)
        bad += diffs
        n += sum(1 for _ in _leaves(want))
    # the stats.py defect is reported, not computed: Pratt above EXACT_LIMIT raises in stats.py
    try:
        S.wilcoxon_signed_rank([0.1 * (i + 1) for i in range(301)], "pratt")
        bad.append("stats.py no longer raises for pratt above EXACT_LIMIT; update the oracle_error case")
    except TypeError:
        code, env = studio(exe, "stats", "paired", "--params", json.dumps({"diffs": [0.1 * (i + 1) for i in range(301)],
                                                                          "zero_method": "pratt"}))
        if code != 1 or (env.get("error") or {}).get("code") != "studio.stats.oracle_error":
            bad.append(f"pratt above EXACT_LIMIT: exit {code}, expected 1 studio.stats.oracle_error")
    # planted perturbation: one changed stats.py value must be reported
    a = {"diffs": [0.4, -0.1, 0.7, 0.2, 0.0, 0.5]}
    code, env = studio(exe, "stats", "paired", "--params", json.dumps(a))
    planted, caught = paired_expected(a), []
    planted["p_two_sided"] += 1e-12
    exact_diff("planted", env.get("result", {}), planted, caught)
    if len(caught) != 1:
        bad.append(f"planted paired perturbation not reported exactly once: {caught}")
    return bad, n


def proportion_expected(a):
    """What `studio stats proportion` must return for params a, assembled from stats.py (contracts/stats-proportion.md)."""
    alt, level = a.get("alternative", "two-sided"), a.get("level", 0.95)
    pick = {"two-sided": "p_two_sided", "greater": "p_greater", "less": "p_less"}[alt]
    r = {"schema": "mg.stats.proportion/1", "alternative": alt, "level": level, "overrides": {}}
    if "k" in a:
        k, n, p0 = a["k"], a["n"], float(a.get("p0", 0.5))
        z = 1.959963984540054 if level == 0.95 else S._z(level)
        b = S.binomial_exact(k, n, p0)
        r.update(form="single", k=k, n=n, p0=p0, estimate=k / n if n > 0 else None, wilson=S.wilson(k, n, z),
                 clopper_pearson=S.clopper_pearson(k, n, level), binomial=b, rule_of_three=S.rule_of_three(k, n),
                 p=b[pick], estimable=n > 0, reason=None if n > 0 else "no trials")
        if "mde_power" in a:
            power, alpha = a["mde_power"], a.get("alpha", 0.05)
            v = S.binomial_mde(n, p0, alpha, power)
            r["mde"] = {"value": v, "power": power, "alpha": alpha, "p0": p0, "n": n,
                        "note": None if v is not None else "no test of size n can reject at this power"}
            if power != S.POWER_TARGET:
                r["overrides"]["POWER_TARGET"] = {"registered": S.POWER_TARGET, "given": power}
    elif "a" in a:
        pa, pb, pc, pd = a["a"], a["b"], a["c"], a["d"]
        m = {"p_two_sided": S.mcnemar_exact(pb, pc, "two-sided"), "p_greater": S.mcnemar_exact(pb, pc, "greater"),
             "p_less": S.mcnemar_exact(pb, pc, "less"), "b": pb, "c": pc, "n_discordant": pb + pc}
        m["p"] = m[pick]
        tot = pa + pb + pc + pd
        r.update(form="paired", a=pa, b=pb, c=pc, d=pd, mcnemar=m,
                 risk_difference=(S.paired_risk_difference_m10 if a.get("newcombe_method") == 10
                                  else S.paired_risk_difference)(pa, pb, pc, pd, level),
                 odds_ratio=S.mcnemar_odds_ratio(pb, pc, level), p=m["p"], estimable=tot > 0,
                 reason=None if tot > 0 else "no pairs")
    else:
        k1, n1, k2, n2 = a["k1"], a["n1"], a["k2"], a["n2"]
        f = S.fisher_exact(k1, n1 - k1, k2, n2 - k2)
        ok = n1 > 0 and n2 > 0
        r.update(form="independent", k1=k1, n1=n1, k2=k2, n2=n2, risk_difference=S.risk_difference(k1, n1, k2, n2, level),
                 fisher=f, p=f[pick], estimable=ok, reason=None if ok else "an arm is empty")
    return clean(r)


def proportion_cases():
    """(name, params) for every reference case of the five proportion methods plus synthetic cases."""
    ref = ROOT / "tests" / "r6" / "stats" / "reference"
    cases = []
    for c in json.loads((ref / "exact_mcnemar.json").read_text(encoding="utf-8"))["cases"]:
        g = c["args"]
        cases.append((f"exact_mcnemar/{c['name']}", {"a": 3, "b": g["b"], "c": g["c"], "d": 4,
                                                     "alternative": g.get("alternative", "two-sided")}))
    for c in json.loads((ref / "exact_binomial.json").read_text(encoding="utf-8"))["cases"]:
        cases.append((f"exact_binomial/{c['name']}", {"k": c["args"]["k"], "n": c["args"]["n"], "p0": c["args"]["p0"]}))
    for c in json.loads((ref / "fisher_exact.json").read_text(encoding="utf-8"))["cases"]:
        ta, tb, tc, td = c["args"]["table"]
        cases.append((f"fisher_exact/{c['name']}", {"k1": ta, "n1": ta + tb, "k2": tc, "n2": tc + td}))
    for c in json.loads((ref / "rule_of_three.json").read_text(encoding="utf-8"))["cases"]:
        cases.append((f"rule_of_three/{c['name']}", {"k": c["args"]["events"], "n": c["args"]["n"]}))
    for c in json.loads((ref / "wilson_ci.json").read_text(encoding="utf-8"))["cases"]:
        cases.append((f"wilson_ci/{c['name']}", {"k": c["args"]["k"], "n": c["args"]["n"]}))
    cases += [
        ("synthetic/n0", {"k": 0, "n": 0, "mde_power": 0.8}),
        ("synthetic/k0_mde", {"k": 0, "n": 50, "p0": 0.1, "mde_power": 0.8}),
        ("synthetic/k_eq_n", {"k": 20, "n": 20, "alternative": "less"}),
        ("synthetic/p0_zero", {"k": 0, "n": 12, "p0": 0}),
        ("synthetic/p0_one", {"k": 12, "n": 12, "p0": 1, "alternative": "greater"}),
        ("synthetic/n200_big_coefficients", {"k": 37, "n": 200, "p0": 0.25, "level": 0.9, "mde_power": 0.9}),
        ("synthetic/n1000", {"k": 480, "n": 1000, "alternative": "less"}),
        ("synthetic/mde_not_reached", {"k": 2, "n": 5, "p0": 0.05, "mde_power": 0.9}),
        ("synthetic/mde_alpha", {"k": 1, "n": 80, "p0": 0.2, "mde_power": 0.8, "alpha": 0.01}),
        ("synthetic/paired", {"a": 10, "b": 7, "c": 2, "d": 11}),
        ("synthetic/paired_b0_c0", {"a": 5, "b": 0, "c": 0, "d": 6}),
        ("synthetic/paired_c0", {"a": 4, "b": 5, "c": 0, "d": 3, "level": 0.9, "alternative": "greater"}),
        ("synthetic/paired_empty", {"a": 0, "b": 0, "c": 0, "d": 0}),
        ("synthetic/paired_large", {"a": 900, "b": 260, "c": 205, "d": 1100}),
        # MG-1129: Newcombe paired method 10 on the rulings-36 tables (Table III) and T1 at 90%; 8 equals the default
        ("synthetic/paired_m8_explicit", {"a": 20, "b": 12, "c": 2, "d": 16, "newcombe_method": 8}),
        *[(f"newcombe_m10/{t}", {"a": t[0], "b": t[1], "c": t[2], "d": t[3], "newcombe_method": 10})
          for t in ((20, 12, 2, 16), (35, 14, 0, 1), (1, 98, 0, 1), (27, 0, 0, 27), (54, 0, 0, 0), (0, 30, 0, 0),
                    (2, 97, 1, 0), (0, 0, 0, 0))],
        ("newcombe_m10/t1_90", {"a": 34, "b": 20, "c": 1, "d": 5, "level": 0.9, "newcombe_method": 10}),
        ("synthetic/independent", {"k1": 12, "n1": 20, "k2": 5, "n2": 20}),
        ("synthetic/independent_empty_arm", {"k1": 0, "n1": 0, "k2": 3, "n2": 9, "alternative": "less"}),
        ("synthetic/independent_large", {"k1": 1300, "n1": 4000, "k2": 1180, "n2": 4100, "level": 0.99}),
    ]
    return cases


def proportion_checks(exe):
    bad, n = [], 0
    for name, a in proportion_cases():
        code, env = studio(exe, "stats", "proportion", "--params", json.dumps(a))
        if code != 0 or not env.get("ok"):
            bad.append(f"{name}: exit {code} {env.get('error')}")
            continue
        want, diffs = proportion_expected(a), []
        exact_diff(name, env["result"], want, diffs)
        bad += diffs
        n += sum(1 for _ in _leaves(want))
    # stats.py raises OverflowError in binomial_exact above n of about 1,030; the command reports it, never a value
    try:
        S.binomial_exact(10, 1100)
        bad.append("stats.py binomial_exact no longer overflows at n = 1100; update the oracle_error case")
    except OverflowError:
        code, env = studio(exe, "stats", "proportion", "--params", json.dumps({"k": 10, "n": 1100}))
        if code != 1 or (env.get("error") or {}).get("code") != "studio.stats.oracle_error":
            bad.append(f"binomial overflow at n = 1100: exit {code}, expected 1 studio.stats.oracle_error")
    # MG-1129: newcombe_method is 8 or 10 and belongs to the paired form
    for refused in ({"newcombe_method": 9}, {"newcombe_method": "10"}, {"newcombe_method": 10.5}, {"k": 3, "n": 9}):
        params = {"a": 1, "b": 2, "c": 3, "d": 4, "newcombe_method": 10} if "k" not in refused else {"newcombe_method": 10}
        params.update(refused)
        code, env = studio(exe, "stats", "proportion", "--params", json.dumps(params))
        if code != 2 or "newcombe_method" not in json.dumps(env.get("error")):
            bad.append(f"newcombe_method refusal {params}: exit {code} {env.get('error')}")
    a = {"k1": 12, "n1": 20, "k2": 5, "n2": 20}
    code, env = studio(exe, "stats", "proportion", "--params", json.dumps(a))
    planted, caught = proportion_expected(a), []
    planted["fisher"]["p_less"] += 1e-12
    exact_diff("planted", env.get("result", {}), planted, caught)
    if len(caught) != 1:
        bad.append(f"planted proportion perturbation not reported exactly once: {caught}")
    return bad, n


def association_expected(a):
    """What `studio stats association` must return for params a, assembled from stats.py (contracts/stats-association.md)."""
    m = a["method"]
    boot = {"resamples": a.get("resamples", S.BOOTSTRAP_RESAMPLES), "seed": a.get("seed", S.BOOTSTRAP_SEED),
            "level": a.get("level", 0.95)}
    r = {"schema": "mg.stats.association/1", "method": m}
    if m in ("spearman", "kendall"):
        fn, row = (S.kendall_tau_b, S.kendall_row) if m == "kendall" else (S.spearman, S.spearman_row)
        if "pair_clusters" in a:
            x = [float(p[0]) for c in a["pair_clusters"] for p in c]
            y = [float(p[1]) for c in a["pair_clusters"] for p in c]
            r.update(estimate=fn(x, y), n=len(x), row=row(clusters=[[tuple(p) for p in c] for c in a["pair_clusters"]], **boot))
        else:
            x, y = [float(v) for v in a["x"]], [float(v) for v in a["y"]]
            r.update(estimate=fn(x, y), n=min(len(x), len(y)))
            if a.get("interval"):
                r["row"] = row(x, y, **boot)
    elif m == "icc":
        r["row"] = S.icc1(a["groups"], **boot)
    elif m in ("auc", "cliff"):
        fn = S.auc_mann_whitney if m == "auc" else S.cliffs_delta
        if "songs" in a:
            r["known_groups"] = S.known_groups([(i, h, lo) for i, (h, lo) in enumerate(a["songs"])], **boot)
        else:
            r["estimate"] = fn(a["high"], a["low"])
            r.update(n_high=len(S._finite(a["high"])), n_low=len(S._finite(a["low"])))  # MG-1877
    elif m == "kappa":
        r["kappa"] = S.cohen_kappa(a["rater1"], a["rater2"])
    elif m == "cluster_mean_t":
        r["test"] = S.cluster_mean_t(a["clusters"], float(a.get("mu", 0.0)))
    else:
        table = a["table"] if "table" in a else S.song_means(a["records"])
        if m == "matrix":
            mat = S.correlation_matrix(table, float(a.get("max_unknown", S.MAX_UNKNOWN_SHARE)), bool(a.get("pearson")))
            r["matrix"] = mat
            if a.get("effective_number"):
                r["effective_number"] = S.effective_number(mat["metrics"], mat["rho"])
                r["linkage"] = S.average_linkage(mat["metrics"], mat["rho"])
                r["clusters"] = S.clusters_at(mat["metrics"], mat["rho"], float(a.get("min_abs_rho", S.REDUNDANT_RHO)))
            if a.get("ci"):
                r["effective_number_ci"] = S.effective_number_ci(table, **boot)
        else:
            r["mtmm"] = S.mtmm(table, a["traits"], a["methods"])
    ov = {}
    for name, key in (("BOOTSTRAP_RESAMPLES", "resamples"), ("BOOTSTRAP_SEED", "seed"), ("MAX_UNKNOWN_SHARE", "max_unknown"),
                      ("REDUNDANT_RHO", "min_abs_rho")):
        if key in a and a[key] != getattr(S, name):
            ov[name] = {"registered": getattr(S, name), "given": a[key]}
    r["overrides"] = ov
    return clean(r)


def association_cases():
    """(name, params): every reference case of the six association methods plus synthetic cases of each method."""
    ref = ROOT / "tests" / "r6" / "stats" / "reference"
    method = {"spearman": "spearman", "kendall_tau_b": "kendall", "mann_whitney_auc": "auc", "icc_oneway": "icc",
              "cohen_kappa": "kappa", "cluster_mean_t": "cluster_mean_t"}
    out = []
    for rid, m in method.items():
        for c in json.loads((ref / f"{rid}.json").read_text(encoding="utf-8"))["cases"]:
            a = {"method": m, **c["args"]}
            if m == "icc":
                a["resamples"] = 50
            out.append((f"{rid}/{c['name']}", a))
    data = HERE.parent / "stats" / "r7" / "data"
    for f in ("association-table.json", "association-records.json", "association-mtmm.json"):
        out.append((f, json.loads((data / f).read_text(encoding="utf-8"))))
    out += [
        ("spearman-row", {"method": "spearman", "x": [1, 2, 2, 3, 4, 4, 4, 5, 6], "y": [1, 3, 2, 2, 5, 4, 6, 6, 5],
                          "interval": True, "resamples": 200, "seed": 7}),
        ("kendall-row-level", {"method": "kendall", "x": [3, 1, 4, 1, 5, 9, 2, 6], "y": [2, 7, 1, 8, 2, 8, 1, 8],
                               "interval": True, "resamples": 150, "level": 0.8}),
        ("kendall-clusters", {"method": "kendall", "clusters": [[[1, 2], [2, 1]], [[3, 4], [4, 3], [5, 6]], [[6, 5], [7, 8]], [[8, 7]]],
                              "resamples": 200}),
        ("spearman-constant", {"method": "spearman", "x": [1, 1, 1], "y": [1, 2, 3]}),
        ("icc-small", {"method": "icc", "groups": [[1, 2], [2, 3], [5, 4]], "resamples": 100, "seed": 3}),
        ("icc-degenerate", {"method": "icc", "groups": [[1], [2]], "resamples": 20}),
        ("cliff", {"method": "cliff", "high": [3, 5, 7, 9], "low": [1, 4, 5, 6, 2]}),
        ("auc-songs", {"method": "auc", "songs": [[[3, 5], [1, 2]], [[7], [4, 5]], [[9, 6], [6]]], "resamples": 200}),
        ("cliff-songs-empty", {"method": "cliff", "songs": [[[], []], [[1], [2]]], "resamples": 30}),
        ("kappa-int", {"method": "kappa", "rater1": [1, 2, 2, 3, 1], "rater2": [1, 2, 3, 3, 2]}),
        ("kappa-one-category", {"method": "kappa", "rater1": ["a", "a"], "rater2": ["a", "a"]}),
        ("cluster-t-mu", {"method": "cluster_mean_t", "clusters": [[0.2, 0.5], [1.0], [0.1, 0.3, 0.4], [0.9]], "mu": 0.25}),
        ("cluster-t-one", {"method": "cluster_mean_t", "clusters": [[1.0, 2.0]]}),
        ("matrix-effective", {**json.loads((data / "association-table.json").read_text(encoding="utf-8")),
                              "effective_number": True, "min_abs_rho": 0.5, "max_unknown": 0.25}),
        ("matrix-ci", {**json.loads((data / "association-table.json").read_text(encoding="utf-8")), "ci": True, "resamples": 60}),
        # MG-901 T012: x and y of different lengths, tied linkage heights, MTMM with 3 traits and 2 methods
        ("spearman-lengths", {"method": "spearman", "x": [1, 2, 3, 4], "y": [4, 3, 1]}),
        ("kendall-lengths", {"method": "kendall", "x": [1, 2, 3], "y": [3, 1, 2, 5]}),
        ("matrix-linkage-ties", {"method": "matrix", "effective_number": True, "min_abs_rho": 0.5,
                                 "table": {"a": {"s1": 1, "s2": 2, "s3": 3, "s4": 4}, "b": {"s1": 1, "s2": 2, "s3": 3, "s4": 4},
                                           "c": {"s1": 4, "s2": 3, "s3": 2, "s4": 1}, "d": {"s1": 2, "s2": 1, "s3": 4, "s4": 3}}}),
        ("mtmm-3x2", {"method": "mtmm",
                      "table": {f"{t}_{m}": {f"s{j}": float((j * (i + 2) + k * 3) % 7) for j in range(8)}
                                for i, t in enumerate("abc") for k, m in enumerate(("m1", "m2"))},
                      "traits": {f"{t}_{m}": t for t in "abc" for m in ("m1", "m2")},
                      "methods": {f"{t}_{m}": m for t in "abc" for m in ("m1", "m2")}}),
        # MG-901 T011: null and string entries are dropped by stats.py `_finite`, never refused or turned into a value
        ("icc-nonnumbers", {"method": "icc", "groups": [[1, 2, None], [3, "x", 5], [2, 2]], "resamples": 30}),
        ("auc-nonnumbers", {"method": "auc", "high": [1, "2", 3, None], "low": [0, 2]}),
        ("cluster-t-nonnumbers", {"method": "cluster_mean_t", "clusters": [[1.0, None], ["x"], [2.5, 3.0], [0.5]]}),
    ]
    for _, a in out:  # stats.py clusters= of spearman/kendall is the command's pair_clusters
        if a["method"] in ("spearman", "kendall") and "clusters" in a:
            a["pair_clusters"] = a.pop("clusters")
    return out


def association_checks(exe):
    bad, n = [], 0
    for name, a in association_cases():
        code, env = stats_call(exe, "association", a)
        if code != 0 or not env.get("ok"):
            bad.append(f"{name}: exit {code} {env.get('error')}")
            continue
        want, diffs = association_expected(a), []
        exact_diff(name, env["result"], want, diffs)
        bad += diffs
        n += sum(1 for _ in _leaves(want))
    a = {"method": "kendall", "x": [1, 2, 2, 3, 4, 4, 4, 5, 6], "y": [1, 3, 2, 2, 5, 4, 6, 6, 5]}
    code, env = studio(exe, "stats", "association", "--params", json.dumps(a))
    planted, caught = association_expected(a), []
    planted["estimate"] += 1e-12
    exact_diff("planted", env.get("result", {}), planted, caught)
    if len(caught) != 1:
        bad.append(f"planted association perturbation not reported exactly once: {caught}")
    return bad, n


R7_DATA = HERE.parent / "stats" / "r7" / "data"


def adjust_expected(a):
    """What `studio stats adjust` must return for params a (contracts/stats-adjust.md)."""
    if "registry" in a:
        reg = json.loads(Path(a["registry"]).read_text(encoding="utf-8"))
        raw = a["p_map"] if "p_map" in a else json.loads(Path(a["p_file"]).read_text(encoding="utf-8"))
        return clean({"schema": "mg.stats.adjust/1", "form": "registry", "families": S.adjust_families(reg, raw)})
    cells = list(zip(a["ids"], a["p"])) if "ids" in a else list(enumerate(a["p"]))
    rows = S.holm(cells, a.get("alpha", 0.05)) if a["correction"] == "holm" else S.bh(cells, a.get("q", 0.05))
    return clean({"schema": "mg.stats.adjust/1", "form": "list", "rows": rows})


def adjust_cases():
    ref = ROOT / "tests" / "r6" / "stats" / "reference"
    out = []
    for rid, corr in (("holm", "holm"), ("bh_fdr", "bh")):
        for c in json.loads((ref / f"{rid}.json").read_text(encoding="utf-8"))["cases"]:
            out.append((f"{rid}/{c['name']}", {"correction": corr, **c["args"]}))
    reg = str(R7_DATA / "adjust-registry.json")
    out += [
        ("registry-file", {"registry": reg, "p": str(R7_DATA / "adjust-p.json")}),
        ("registry-inline", {"registry": reg, "p": {"E01.a": 0.01, "E01.b": 0.01, "E03.a": 0.02, "x.1": 0.2, "x.10": 0.01}}),
        ("registry-none-run", {"registry": reg, "p": {}}),
        ("holm-ties", {"correction": "holm", "p": [0.02, 0.01, 0.02, 0.01, 0.5]}),
        ("holm-not-run", {"correction": "holm", "p": [0.001, None, 0.002], "ids": ["a", "b", "c"]}),
        ("holm-clamp", {"correction": "holm", "p": [-0.1, 1.7, 0, 1], "alpha": 0.2}),
        ("bh-ties-q", {"correction": "bh", "p": [0.04, 0.04, 0.01, None, 0.03], "q": 0.2}),
        ("bh-all", {"correction": "bh", "p": [0.001, 0.002, 0.003]}),
        ("empty", {"correction": "bh", "p": []}),
    ]
    for _, a in out:  # registry form: a p file is p_file, an inline object p_map
        if "registry" in a:
            key = "p_file" if isinstance(a["p"], str) else "p_map"
            a[key] = a.pop("p")
    return out


def bootstrap_expected(a):
    stat = S.median if a.get("statistic") == "median" else S.mean
    kw = {"resamples": a.get("resamples", S.BOOTSTRAP_RESAMPLES), "seed": a.get("seed", S.BOOTSTRAP_SEED),
          "level": a.get("level", 0.95), "effect": a.get("effect", "statistic")}
    if a["method"] == "percentile":
        row = S.percentile_bootstrap_ci(a["units"], stat, **kw)
    elif a["method"] == "cluster":
        row = S.cluster_bootstrap_ci(a["clusters"], stat, **kw)
    else:
        row = S.bca_ci(a.get("units", ()), stat, clusters=a.get("clusters"), **kw)
    ov = {}
    for name, key in (("BOOTSTRAP_RESAMPLES", "resamples"), ("BOOTSTRAP_SEED", "seed")):
        if key in a and a[key] != getattr(S, name):
            ov[name] = {"registered": getattr(S, name), "given": a[key]}
    return clean({"schema": "mg.stats.bootstrap/1", "method": a["method"], "statistic": a.get("statistic", "mean"),
                  "row": row, "overrides": ov})


def bootstrap_cases():
    ref = ROOT / "tests" / "r6" / "stats" / "reference"
    out = []
    for rid, m, key in (("percentile_bootstrap_ci", "percentile", "units"), ("cluster_bootstrap_ci", "cluster", "clusters")):
        for c in json.loads((ref / f"{rid}.json").read_text(encoding="utf-8"))["cases"]:
            out.append((f"{rid}/{c['name']}", {"method": m, key: c["args"][key]}))
    u = [0.5, 1.2, 2.0, 2.4, 3.1, 5.5, -0.7, 4.2]
    cl = [[0.2, 1.0], [2.5, 3.1], [], [-0.4, 0.8, 1.1], [1.7]]
    out += [
        ("percentile-median", {"method": "percentile", "units": u, "statistic": "median", "resamples": 500, "seed": 3}),
        ("percentile-one", {"method": "percentile", "units": [2.5], "resamples": 20}),
        ("percentile-empty", {"method": "percentile", "units": []}),
        ("cluster-level", {"method": "cluster", "clusters": cl, "resamples": 400, "level": 0.9, "effect": "shift"}),
        ("cluster-one-cluster", {"method": "cluster", "clusters": [[1.0, 2.0, 4.0]], "resamples": 50}),
        ("bca-units", {"method": "bca", "units": u, "resamples": 2000}),
        ("bca-median", {"method": "bca", "units": u, "statistic": "median", "resamples": 700, "seed": 9}),
        ("bca-clusters", {"method": "bca", "clusters": cl, "resamples": 900}),
        ("bca-one", {"method": "bca", "units": [4.0]}),
        ("bca-flat", {"method": "bca", "units": [2, 2, 2, 2], "resamples": 50}),
        ("bca-empty-clusters", {"method": "bca", "clusters": [[], [3.0]], "resamples": 10}),
    ]
    return out


def adjust_bootstrap_checks(exe):
    bad, n = [], 0
    reg = R7_DATA / "adjust-registry.json"
    before = reg.read_bytes()
    for cmd, cases, expected in (("adjust", adjust_cases(), adjust_expected), ("bootstrap", bootstrap_cases(), bootstrap_expected)):
        for name, a in cases:
            code, env = stats_call(exe, cmd, a)
            if code != 0 or not env.get("ok"):
                bad.append(f"{cmd} {name}: exit {code} {env.get('error')}")
                continue
            want, diffs = expected(a), []
            exact_diff(f"{cmd} {name}", env["result"], want, diffs)
            bad += diffs
            n += sum(1 for _ in _leaves(want))
    if reg.read_bytes() != before:
        bad.append("the hand-built registry changed during stats adjust runs (must be read only)")
    a = {"method": "bca", "units": [0.5, 1.2, 2.0, 2.4, 3.1, 5.5], "resamples": 300}
    code, env = studio(exe, "stats", "bootstrap", "--params", json.dumps(a))
    planted, caught = bootstrap_expected(a), []
    planted["row"]["acceleration"] += 1e-12
    exact_diff("planted", env.get("result", {}), planted, caught)
    if len(caught) != 1:
        bad.append(f"planted bootstrap perturbation not reported exactly once: {caught}")
    return bad, n


# ---- MG-903: `studio stats power` against stats.py, field by field ----
DESIGN_FUNCS = {"wilcoxon": "power_wilcoxon", "sign": "power_sign", "mcnemar": "power_mcnemar", "tost": "power_tost",
                "binomial_less": "power_binomial_less", "binomial_mde": "binomial_mde", "wilson_halfwidth": "wilson_halfwidth",
                "newcombe_halfwidth": "newcombe_halfwidth", "spearman_halfwidth": "spearman_halfwidth",
                "retrodesign": "retrodesign", "design_effect": "design_effect", "effective_n": "effective_n"}


def power_expected(a):
    """What `studio stats power` must return for params a (contracts/stats-power.md); raises what stats.py raises."""
    reps, seed = a.get("reps", S.POWER_REPS), a.get("seed", S.POWER_SEED)
    r = {"schema": "mg.stats.power/1"}
    if "design" in a:
        d = dict(a["design"])
        test, search = d.pop("test"), d.pop("search", False)
        fn = getattr(S, DESIGN_FUNCS[test])
        if test in ("wilcoxon", "sign"):
            row = fn(d["n"], d["effect"], d.get("alpha", 0.05), reps=reps, seed=seed)
        else:
            row = fn(**d)
        r.update(form="design", test=test, row=row if isinstance(row, dict) else {"value": row}, n_for_power=None, mde=None)
        if search:
            alpha = d.get("alpha", 0.05)
            if test == "mcnemar":
                f = lambda k: S.power_mcnemar(k, d["p_b"], d["p_c"], alpha, d.get("alternative", "greater"))["power"]
                r["n_for_power"] = S.n_for_power(f, n_max=2000)
            else:
                small = max(1000, reps // 5)
                r["n_for_power"] = S.n_for_power(lambda k: fn(k, d["effect"], alpha, reps=small, seed=seed)["power"], n_max=1000)
                r["mde"] = S.mde(lambda e: fn(d["n"], e, alpha, reps=small, seed=seed)["power"])
    else:
        if "entry" in a:
            import freeze  # scripts/experiments, on sys.path
            entries, _ = freeze.load(ROOT)
            eid = "E%02d" % int(a["entry"].upper().lstrip("E").lstrip("-"))
            text = entries[eid].fields.get(freeze.UNITS_FIELD, "")
            r.update(form="entry", entry=eid)
        else:
            text = a["units_text"]
            r["form"] = "units"
        r["sizing"] = S.size_entry(text, reps, seed, a.get("searches", True))
        r["freeze_problem"] = S.freeze_problem(r["sizing"])
    over = {}
    for key, name, reg in (("reps", "POWER_REPS", S.POWER_REPS), ("seed", "POWER_SEED", S.POWER_SEED)):
        if key in a and a[key] != reg:
            over[name] = {"registered": reg, "given": a[key]}
    r["overrides"] = over
    return clean(r)


def power_cases():
    """(name, params): power_reference.json cases, synthetic designs of every test (edge values included), searches on
    for one wilcoxon and one mcnemar design, hand-built units texts and every entry of the experiments file."""
    ref = json.loads((ROOT / "tests" / "r6" / "stats" / "power_reference.json").read_text(encoding="utf-8"))
    cases = []
    for i, c in enumerate(ref["cases"]):
        k = c["kind"]
        if k in ("wilcoxon", "sign"):
            d = {"test": k, "n": c["n"], "effect": c["effect"], "alpha": c["alpha"]}
            cases.append((f"reference/{i}/{k}", {"design": d, "reps": 2000}))
        elif k == "mcnemar":
            cases.append((f"reference/{i}/{k}", {"design": {"test": k, "n": c["n"], "p_b": c["p_b"], "p_c": c["p_c"], "alpha": c["alpha"]}}))
        elif k == "wilson_halfwidth":
            cases.append((f"reference/{i}/{k}", {"design": {"test": k, "n": c["n"], "p": c["p"]}}))
        elif k == "tost":
            cases.append((f"reference/{i}/{k}", {"design": {"test": k, "n": c["n"], "margin": c["margin"], "effect": c["effect"], "alpha": c["alpha"]}}))
        elif k == "retrodesign":
            cases.append((f"reference/{i}/{k}", {"design": {"test": k, "true_effect": c["true_effect"], "se": c["se"], "alpha": c["alpha"]}}))
    syn = [
        {"design": {"test": "wilcoxon", "n": 8, "effect": 0}, "reps": 500},
        {"design": {"test": "wilcoxon", "n": 4, "effect": 1.2}, "reps": 300, "seed": 3},
        {"design": {"test": "wilcoxon", "n": 10, "effect": 0.9, "search": True}, "reps": 1000},
        {"design": {"test": "sign", "n": 15, "effect": 0.5, "alpha": 0.1}, "reps": 700},
        {"design": {"test": "mcnemar", "n": 22, "p_b": 0.0, "p_c": 0.0}},
        {"design": {"test": "mcnemar", "n": 26, "p_b": 0.35, "p_c": 0.05, "alternative": "two-sided"}},
        {"design": {"test": "mcnemar", "n": 14, "p_b": 0.1, "p_c": 0.4, "alternative": "less", "alpha": 0.1}},
        {"design": {"test": "tost", "n": 30, "margin": 0.4, "effect": 0.1, "sd": 1.5}},
        {"design": {"test": "tost", "n": 3, "margin": 1}},
        {"design": {"test": "binomial_less", "n": 50, "p1": 0.05, "p0": 0.2}},
        {"design": {"test": "binomial_mde", "n": 0, "p0": 0.2}},
        {"design": {"test": "binomial_mde", "n": 60, "p0": 0.25, "power": 0.9}},
        {"design": {"test": "wilson_halfwidth", "n": 17, "p": 0}},
        {"design": {"test": "newcombe_halfwidth", "n1": 40, "p1": 0.3, "n2": 35, "p2": 0.2}},
        {"design": {"test": "newcombe_halfwidth", "n1": 9, "p1": 1, "n2": 9, "p2": 0, "z": 2.5}},
        {"design": {"test": "spearman_halfwidth", "n": 3, "rho": 0.4}},
        {"design": {"test": "spearman_halfwidth", "n": 25, "rho": -1, "level": 0.9}},
        {"design": {"test": "retrodesign", "true_effect": 0, "se": 0.3}},
        {"design": {"test": "retrodesign", "true_effect": -0.4, "se": 0.2}},
        {"design": {"test": "retrodesign", "true_effect": 0.2, "se": 0.1}},
        {"design": {"test": "design_effect", "cluster_size": 17, "icc": 0.3}},
        {"design": {"test": "design_effect", "cluster_size": 4}},
        {"design": {"test": "effective_n", "units": 50, "cluster_size": 17, "icc": 0.3}},
        {"design": {"test": "effective_n", "units": 40}},
    ]
    cases += [(f"synthetic/{i}/{c['design']['test']}", c) for i, c in enumerate(syn)]
    texts = [
        "precision-only, half-width <= 0.08, n = 40",
        "precision-only, half-width of .1",
        "Precision-only label; n = 40, Wilcoxon signed-rank, d 0.3",
        "Descriptive census of all songs, no inferential test",
        "Wilcoxon signed-rank, d 0.5",
        "n = 24 songs, Wilcoxon signed-rank, d 0.6",
        "n = 51 songs in 3 albums, cluster size m = 17, ICC 0.2, Wilcoxon signed-rank, one-sided alpha 0.0125, d 0.5",
        "n = 51, cluster size 17, sign test, d 0.5",
        "n = 30 pairs, McNemar, p_b 0.3, one-sided alpha 0.05",
        "n = 30 pairs, McNemar, p_b 0.3, p_c 0.1",
        "n = 20, Wilcoxon signed-rank",
        "\u00e9n = 20, Wilcoxon signed-rank, d 0.4",
        "caf\u00e9 d 0.4, n = 12, sign test",
    ]
    cases += [(f"units/{i}", {"units_text": t, "searches": False, "reps": 2000}) for i, t in enumerate(texts)]
    import freeze
    entries, _ = freeze.load(ROOT)
    for eid in sorted(entries):
        cases.append((f"entry/{eid}", {"entry": eid, "experiments": str(ROOT / freeze.EXPERIMENTS), "searches": False}))
    sized = [e for e in sorted(entries) if S.size_entry(entries[e].fields.get(freeze.UNITS_FIELD, ""), 2000, searches=False)["kind"]
             in ("wilcoxon_signed_rank", "sign")][:2]
    for eid in sized:
        cases.append((f"entry/{eid}/searches", {"entry": eid.replace("E", "e-"), "experiments": str(ROOT / freeze.EXPERIMENTS), "reps": 5000}))
    return cases


def power_checks(exe):
    bad, n = [], 0
    for name, a in power_cases():
        try:
            want = power_expected(a)
        except (OverflowError, ZeroDivisionError) as e:
            code, env = studio(exe, "stats", "power", "--params", json.dumps(a))
            if code != 1 or (env.get("error") or {}).get("code") != "studio.stats.oracle_error" or str(e) not in (env.get("error") or {}).get("message", ""):
                bad.append(f"{name}: stats.py raises {e!r}; command exit {code} {env.get('error')}")
            n += 1
            continue
        code, env = stats_call(exe, "power", a)
        if code != 0 or not env.get("ok"):
            bad.append(f"{name}: exit {code} {env.get('error')}")
            continue
        diffs = []
        exact_diff(name, env["result"], want, diffs)
        bad += diffs
        n += sum(1 for _ in _leaves(want))
    # planted perturbation: one changed stats.py value must be reported
    a = {"design": {"test": "retrodesign", "true_effect": 0.3, "se": 0.2}}
    code, env = studio(exe, "stats", "power", "--params", json.dumps(a))
    planted, caught = power_expected(a), []
    planted["row"]["type_s"] += 1e-15
    exact_diff("planted", env.get("result", {}), planted, caught)
    if len(caught) != 1:
        bad.append(f"planted power perturbation not reported exactly once: {caught}")
    return bad, n


# ---- MG-904: `studio stats multiverse` against stats.py, field by field, SVG bytes included ----
def multiverse_checks(exe):
    """Every planted case of multiverse_reference.json and the make_pins edge tables (first_seed, cluster_percentile
    with min_clusters below and above, no usable unit, all-equal estimates, invalid names), written as files; the
    refusals of multiverse_main and E39; a planted perturbation."""
    import hashlib
    sys.path.insert(0, str(ROOT / "tests" / "r6" / "stats" / "r7"))
    import make_pins  # noqa: E402  (the oracle side of the pins; imports only stats.py)
    ref = json.loads((ROOT / "tests" / "r6" / "stats" / "multiverse_reference.json").read_text(encoding="utf-8"))["cases"]
    tables = [(n, c["declaration"], c["raw"]["rows"], c["frozen_estimate"]) for n, c in ref.items()]
    tables += make_pins.multiverse_synthetic()
    bad, n = [], 0
    with tempfile.TemporaryDirectory(prefix="mg904-parity-") as tmp:
        t = Path(tmp)

        def files(name, decl, rows, sha=None, **extra):
            raw = (json.dumps({"schema": "mg.multiverse.raw/1", "rows": rows}, indent=1) + "\n").encode("utf-8")
            (t / f"{name}-raw.json").write_bytes(raw)
            d = dict(decl, raw_sha256=sha or hashlib.sha256(raw).hexdigest(), **extra)
            (t / f"{name}-decl.json").write_text(json.dumps(d), encoding="utf-8")
            return d, ["--declaration", str(t / f"{name}-decl.json"), "--raw", str(t / f"{name}-raw.json")]

        def expected(decl, rows, frozen, source="declaration"):
            curve = S.specification_curve(decl, rows, frozen, source)
            svg = S.curve_svg(curve)
            raw_sha = decl["raw_sha256"]
            over = {}
            if decl.get("resamples", S.MULTIVERSE_RESAMPLES) != S.MULTIVERSE_RESAMPLES:
                over["MULTIVERSE_RESAMPLES"] = {"registered": S.MULTIVERSE_RESAMPLES, "given": decl["resamples"]}
            return clean({"schema": "mg.stats.multiverse/1", "curve": curve, "svg": svg,
                          "svg_sha256": hashlib.sha256(svg.encode("utf-8")).hexdigest(), "raw_sha256": raw_sha, "overrides": over})

        for name, decl, rows, frozen in tables:
            d, args = files(name, decl, rows, frozen_estimate=frozen)
            problems = S.validate_multiverse(d, rows)
            code, env = studio(exe, "stats", "multiverse", *args)
            n += 1
            if problems:
                msg = (env.get("error") or {}).get("message", "")
                if code != 2 or msg != "; ".join(problems):
                    bad.append(f"multiverse {name}: stats.py refuses {problems}; command exit {code} {msg!r}")
                continue
            if code != 0 or not env.get("ok"):
                bad.append(f"multiverse {name}: exit {code} {env.get('error')}")
                continue
            want, diffs = expected(d, rows, frozen), []
            exact_diff(f"multiverse/{name}", env["result"], want, diffs)
            bad += diffs
            n += sum(1 for _ in _leaves(want))
        # result.json and manifest paths, and the refusals (stats.py multiverse_main and E39 texts)
        case = ref["robust"]
        d, args = files("robust", case["declaration"], case["raw"]["rows"])
        (t / "result.json").write_text(json.dumps({"primary": {"estimate": case["frozen_estimate"]}}), encoding="utf-8")
        (t / "manifest.json").write_text(json.dumps({"raw_tables": {"raw.json": d["raw_sha256"]}}), encoding="utf-8")
        code, env = studio(exe, "stats", "multiverse", *args, "--result", str(t / "result.json"), "--manifest", str(t / "manifest.json"))
        diffs = []
        exact_diff("multiverse/robust-result", env.get("result", {}), expected(d, case["raw"]["rows"], case["frozen_estimate"], "result.json"), diffs)
        bad += diffs if code == 0 else [f"multiverse robust with result.json: exit {code} {env.get('error')}"]
        (t / "other.json").write_text(json.dumps({"raw_tables": {"raw.json": "f" * 64}}), encoding="utf-8")
        (t / "missing.json").write_text(json.dumps({"raw_tables": {"not_representable": "planted"}}), encoding="utf-8")
        (t / "result-other.json").write_text(json.dumps({"primary": {"estimate": -1.0}}), encoding="utf-8")
        _, sha_args = files("sha", case["declaration"], case["raw"]["rows"], sha="0" * 64, frozen_estimate=1.0)
        _, fz_args = files("fz", case["declaration"], case["raw"]["rows"], frozen_estimate=2.75)
        refusals = [
            (sha_args, "raw table sha256 differs from the declaration (copied from the run's manifest)"),
            (args + ["--manifest", str(t / "missing.json"), "--params", '{"frozen_estimate": 1}'], "raw table not listed in the source manifest (raw_tables)"),
            (args + ["--manifest", str(t / "other.json"), "--params", '{"frozen_estimate": 1}'],
             f"raw table sha256 {d['raw_sha256']} differs from the source manifest {'f' * 64}"),
            (args, "no frozen estimate: no result.json and no frozen_estimate in the declaration"),
            (fz_args + ["--result", str(t / "result-other.json")], "frozen_estimate in the declaration differs from result.json"),
            (fz_args + ["--params", '{"frozen_estimate": 1.0}'], "frozen_estimate param differs from the declaration"),
        ]
        for words, why in refusals:
            code, env = studio(exe, "stats", "multiverse", *words)
            n += 1
            if code != 2 or (env.get("error") or {}).get("message") != why:
                bad.append(f"multiverse refusal {why!r}: exit {code} {env.get('error')}")
        # planted perturbation: one changed stats.py value must be reported
        code, env = studio(exe, "stats", "multiverse", *fz_args)
        planted, caught = expected(dict(d, frozen_estimate=2.75), case["raw"]["rows"], 2.75), []
        planted["curve"]["summary"]["same_sign_share"] -= 1e-12
        exact_diff("planted", env.get("result", {}), planted, caught)
        if len(caught) != 1:
            bad.append(f"planted multiverse perturbation not reported exactly once: {caught}")
    return bad, n


# MG-905 coverage report (FR-007): every VALIDATED_METHODS id and every function ported in MG-903/MG-904 needs at least
# one parity case. The stats.py functions are wrapped while the r7 checks run and record their names when called (at
# any depth: a composite routine counts for the functions it calls).
PORTED = ("_wilcoxon_critical", "power_wilcoxon", "power_sign", "power_mcnemar", "power_tost", "power_binomial_less",
          "binomial_mde", "wilson_halfwidth", "newcombe_halfwidth", "spearman_halfwidth", "retrodesign", "design_effect",
          "effective_n", "n_for_power", "size_entry", "freeze_problem", "validate_multiverse", "specification_curve",
          "curve_svg", "paired_risk_difference_m10")
TRACE = set()


def trace_stats():
    def wrap(name, fn):
        def traced(*args, **kw):
            TRACE.add(name)
            return fn(*args, **kw)
        return traced
    for name in set(S.VALIDATED_METHODS.values()) | set(PORTED):
        setattr(S, name, wrap(name, getattr(S, name)))


def memoize_power_simulations():
    """stats.power_wilcoxon and power_sign are seeded simulations (random.Random(seed) when no rng is passed), so equal
    arguments give equal results. The power cases, their n and MDE searches and the make_pins power table repeat about a
    third of these calls; each distinct call now runs once and every caller gets its own copy of the result."""
    def memo(fn):
        cache = {}

        def cached(*args, **kw):
            if kw.get("rng") is not None:
                return fn(*args, **kw)
            key = repr((args, sorted(kw.items())))
            if key not in cache:
                cache[key] = fn(*args, **kw)
            return copy.deepcopy(cache[key])
        return cached
    for name in ("power_wilcoxon", "power_sign"):
        setattr(S, name, memo(getattr(S, name)))


def coverage_report(called):
    """(failures, report line) of the parity coverage over the validated ids and the ported functions."""
    missing = [f"no parity case for validated id {mid} ({fn})" for mid, fn in S.VALIDATED_METHODS.items() if fn not in called]
    missing += [f"no parity case for ported function {fn}" for fn in PORTED if fn not in called]
    covered = sum(fn in called for fn in S.VALIDATED_METHODS.values())
    return missing, (f"covered {covered}/{len(S.VALIDATED_METHODS)} validated ids; ported functions covered: "
                     f"{', '.join(fn for fn in PORTED if fn in called)}")


def oracle_python_differs():
    """Chore C48-2 (lead decision 2026-12-07): the stats.py parity oracle is pinned to the CPython version the pins
    were recorded with (tests/r6/stats/r7/pins/crt.json "python", major.minor). Another CPython (for example 3.15,
    whose math.lgamma differs) is never passed, failed or re-pinned: the test reports Not Run with the reason. The same
    holds on a runtime whose runtime pin set was recorded without that CPython (no stats.py oracle files for it)."""
    sys.path.insert(0, str(ROOT / "tests" / "r6" / "stats" / "r7"))
    import make_pins  # noqa: E402  (imports only stats.py)
    return make_pins.oracle_not_run()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--core-tests", required=True)
    ap.add_argument("--studio-core")
    a = ap.parse_args()
    reason = oracle_python_differs()
    if reason:
        print(f"r6_stats_parity: Not Run ({reason})")
        return 0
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
    # chore C42: the C++ exp/erfc/lgamma against live Python on this machine (bit-exact on one runtime; a planted 1 ULP
    # split must fail), from `r7_stats_check python_math_dump`.
    with tempfile.TemporaryDirectory(prefix="c42-math-") as tmp:
        dump = Path(tmp) / "cpp-math.json"
        proc = subprocess.run([str(Path(a.core_tests).resolve()), "r7_stats_check", "python_math_dump",
                               str(ROOT / "tests" / "r6" / "stats" / "r7" / "pins"), str(dump)], capture_output=True, text=True, timeout=240)
        cmp = subprocess.run([sys.executable, "-I", str(ROOT / "tests" / "r6" / "stats" / "r7" / "make_pins.py"), "--compare-cpp", str(dump)],
                             capture_output=True, text=True, timeout=600) if proc.returncode == 0 else proc
        for line in cmp.stdout.splitlines():
            if line.startswith("CRT differs"):
                print(line)
        if cmp.returncode != 0:
            failures.append("C++ math vs live Python: " + (cmp.stdout + cmp.stderr).strip())
    pub_bad, pub_n = published_checks()
    failures += [f"published {b}" for b in pub_bad]
    r7_note = ""
    if a.studio_core:
        memoize_power_simulations()
        trace_stats()
        r7_bad, r7_n = r7_checks(a.studio_core)
        p_bad, p_n = paired_checks(a.studio_core)
        q_bad, q_n = proportion_checks(a.studio_core)
        s_bad, s_n = association_checks(a.studio_core)
        b_bad, b_n = adjust_bootstrap_checks(a.studio_core)
        w_bad, w_n = power_checks(a.studio_core)
        m_bad, m_n = multiverse_checks(a.studio_core)
        failures += [f"r7 {b}" for b in r7_bad + p_bad + q_bad + s_bad + b_bad + w_bad + m_bad]
        cov_bad, cov_line = coverage_report(TRACE)
        failures += cov_bad
        planted_bad, _ = coverage_report(TRACE - {"fisher_exact"})  # planted: one id without cases is reported
        if planted_bad != ["no parity case for validated id fisher_exact (fisher_exact)"]:
            failures.append(f"coverage self-check: dropping fisher_exact reported {planted_bad}")
        print(cov_line)
        r7_note = (f", {r7_n} studio stats describe values, {p_n} stats paired values, {q_n} stats proportion values, "
                   f"{s_n} stats association values, {b_n} stats adjust/bootstrap values, {w_n} stats power values and {m_n} stats multiverse values equal to stats.py; "
                   f"{len(DATA_ROUTED)} cases outside the inline schema subset given as --data")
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
