"""governance.r6_stats_tost (MG-708, R6-122): equivalence tests (TOST) in scripts/experiments/stats.py.

  python -I tests/r6/stats/test_tost.py [--evidence FILE]

Checks, against computations written here independently of the package: paired-location TOST p-values by brute-force
enumeration of every sign assignment, the exact Hodges-Lehmann 90% and 95% limits from the enumerated signed-rank null,
Fisher-z correlation TOST by statistics.NormalDist, Newcombe 90%/95% proportion intervals from Wilson limits written
here; each of the four outcome labels from a planted input; the result fields; edge cases. Offline.
"""
import itertools
import json
import math
import sys
from pathlib import Path
from statistics import NormalDist

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))  # python -I leaves the script directory off sys.path
import stats as S  # noqa: E402

FIELDS = ("kind", "margin", "estimate", "interval90", "interval95", "p_lower", "p_upper", "p_tost", "p_difference",
          "equivalent", "different", "outcome", "method", "n")
N = NormalDist()
failures, notes = [], {}


def check(ok, what):
    if not ok:
        failures.append(what)
        print("FAIL", what)


def near(a, b, tol=1e-9):
    return (math.isinf(a) and math.isinf(b) and a == b) or (math.isnan(a) and math.isnan(b)) or abs(a - b) <= tol


# ---- independent references
def brute_wilcoxon(diffs):
    """(P(W+ >= obs), P(W+ <= obs), two-sided) by enumerating all 2^n signs of the mid-ranks of the non-zero diffs."""
    d = [x for x in diffs if x != 0]
    a = sorted(abs(x) for x in d)
    rank = {v: (a.index(v) + 1 + len(a) - a[::-1].index(v)) / 2 for v in a}
    ranks = [rank[abs(x)] for x in d]
    obs = sum(r for r, x in zip(ranks, d) if x > 0)
    ws = [sum(r for r, s in zip(ranks, signs) if s) for signs in itertools.product((0, 1), repeat=len(d))]
    ge = sum(w >= obs - 1e-9 for w in ws) / len(ws)
    le = sum(w <= obs + 1e-9 for w in ws) / len(ws)
    return ge, le, min(1.0, 2 * min(ge, le))


def brute_hl(diffs, level):
    """Exact HL limits: C = 1 + max{k: P(T+ <= k) <= alpha/2} with T+ enumerated over the ranks 1..n."""
    n = len(diffs)
    ts = [sum(r for r, s in zip(range(1, n + 1), signs) if s) for signs in itertools.product((0, 1), repeat=n)]
    half, c = (1 - level) / 2, 0
    for k in range(n * (n + 1) // 2 + 1):
        if sum(t <= k for t in ts) / len(ts) <= half + 1e-12:
            c = k + 1
        else:
            break
    walsh = sorted((diffs[i] + diffs[j]) / 2 for i in range(n) for j in range(i, n))
    return (-math.inf, math.inf) if c == 0 else (walsh[c - 1], walsh[len(walsh) - c])


def wilson_here(k, n, z):
    p = k / n
    centre = (p + z * z / (2 * n)) / (1 + z * z / n)
    half = z / (1 + z * z / n) * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n))
    return centre - half, centre + half


def hybrid_here(k1, n1, k2, n2, level):
    z = N.inv_cdf(1 - (1 - level) / 2)
    p1, p2 = k1 / n1, k2 / n2
    (l1, u1), (l2, u2) = wilson_here(k1, n1, z), wilson_here(k2, n2, z)
    return p1 - p2 - math.hypot(p1 - l1, u2 - p2), p1 - p2 + math.hypot(u1 - p1, p2 - l2)


def paired_here(a, b, c, d, level, method=8):
    """Newcombe 1998 paired score: method 8 plain phi, method 10 numerator max(ad - bc - n/2, 0) when ad > bc."""
    z = N.inv_cdf(1 - (1 - level) / 2)
    n = a + b + c + d
    p1, p2 = (a + b) / n, (a + c) / n
    (l1, u1), (l2, u2) = wilson_here(a + b, n, z), wilson_here(a + c, n, z)
    den = (a + b) * (c + d) * (a + c) * (b + d)
    top = a * d - b * c
    if method == 10 and top > 0:
        top = max(top - n / 2, 0)
    phi = top / math.sqrt(den) if den else 0.0
    lo = p1 - p2 - math.sqrt((p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2)
    hi = p1 - p2 + math.sqrt((u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2)
    return lo, hi


# ---- checks
PAIRED = [0.11, -0.04, 0.025, 0.07, -0.015, 0.13, 0.055, -0.08, 0.035, 0.09]


def paired_location():
    m = 0.2
    r = S.tost_paired(PAIRED, m)
    ge, _, _ = brute_wilcoxon([x + m for x in PAIRED])
    _, le, _ = brute_wilcoxon([x - m for x in PAIRED])
    _, _, two = brute_wilcoxon(PAIRED)
    check(near(r["p_lower"], ge) and near(r["p_upper"], le) and near(r["p_tost"], max(ge, le)),
          f"paired TOST p {r['p_lower']}, {r['p_upper']} vs brute force {ge}, {le}")
    check(near(r["p_difference"], two), f"paired difference p {r['p_difference']} vs {two}")
    for key, level in (("interval90", 0.90), ("interval95", 0.95)):
        want = brute_hl(PAIRED, level)
        check(all(near(x, y) for x, y in zip(r[key], want)), f"HL {key} {r[key]} vs {want}")
    walsh = sorted((PAIRED[i] + PAIRED[j]) / 2 for i in range(10) for j in range(i, 10))
    check(len(walsh) == 55 and near(r["estimate"], walsh[27]),
          f"HL estimate (median of 55 Walsh averages) {r['estimate']}")
    check(r["hl_order"] == 11, f"n = 10, 90%: C = 11 (P(T+ <= 10) = 0.042 <= 0.05 < P(T+ <= 11)), got {r['hl_order']}")
    notes["paired"] = r


def correlation():
    for kind, r_, n, m in (("spearman", 0.08, 120, 0.25), ("pearson", -0.12, 60, 0.3)):
        got = S.tost_correlation(r_, n, m, kind)
        se = math.sqrt((1 + r_ * r_ / 2) / (n - 3)) if kind == "spearman" else 1 / math.sqrt(n - 3)
        z = math.atanh(r_)
        pl = 1 - N.cdf((z + math.atanh(m)) / se)
        pu = N.cdf((z - math.atanh(m)) / se)
        z90 = N.inv_cdf(0.95)
        check(near(got["p_lower"], pl, 1e-12) and near(got["p_upper"], pu, 1e-12), f"{kind} TOST p {got}")
        check(near(got["interval90"][0], math.tanh(z - z90 * se), 1e-12)
              and near(got["interval90"][1], math.tanh(z + z90 * se), 1e-12), f"{kind} 90% interval {got}")
        check(near(got["p_difference"], 2 * (1 - N.cdf(abs(z) / se)), 1e-12), f"{kind} difference p")
        notes[f"correlation_{kind}"] = got


def proportions():
    for k1, n1, k2, n2, m in ((56, 70, 48, 80, 0.15), (9, 10, 3, 10, 0.2), (30, 100, 28, 100, 0.12)):
        got = S.tost_proportions(k1, n1, k2, n2, m)
        for key, level in (("interval90", 0.90), ("interval95", 0.95)):
            want = hybrid_here(k1, n1, k2, n2, level)
            check(all(near(x, y) for x, y in zip(got[key], want)), f"hybrid {key} {got[key]} vs {want}")
        check(got["equivalent"] == (-m < got["interval90"][0] and got["interval90"][1] < m), "hybrid equivalence")
    for a, b, c, d, m in ((40, 5, 6, 49, 0.1), (12, 9, 2, 7, 0.2), (20, 12, 2, 16, 0.4)):
        for method in (8, 10):  # MG-1129: 8 is the default; 10 only when asked
            got = (S.tost_paired_proportions(a, b, c, d, m) if method == 8
                   else S.tost_paired_proportions(a, b, c, d, m, newcombe_method=10))
            tag = "newcombe_paired_score_m10_tost" if method == 10 else "newcombe_paired_score_tost"
            check(got["method"] == tag, f"paired TOST method {method}: {got['method']}")
            for key, level in (("interval90", 0.90), ("interval95", 0.95)):
                want = paired_here(a, b, c, d, level, method)
                check(all(near(x, y) for x, y in zip(got[key], want)), f"paired m{method} {key} {got[key]} vs {want}")
        check(S.tost_paired_proportions(a, b, c, d, m, newcombe_method=8) == S.tost_paired_proportions(a, b, c, d, m),
              "newcombe_method=8 differs from the default")
    for bad in (9, "10", 10.0, True):
        try:
            S.tost_paired_proportions(20, 12, 2, 16, 0.4, newcombe_method=bad)
            check(False, f"newcombe_method={bad!r} accepted")
        except ValueError:
            pass
    notes["proportions"] = S.tost_proportions(30, 100, 28, 100, 0.12)


def labels():
    cases = {
        "difference": S.tost_paired([0.9, 1.1, 1.0, 0.95, 1.2, 0.85, 1.05, 0.98, 1.15, 0.9], 0.2),
        "equivalent within +/-0.2": S.tost_paired(PAIRED, 0.2),
        "difference but within margin": S.tost_paired([0.05, 0.04, 0.06, 0.045, 0.055, 0.05, 0.035, 0.065, 0.042,
                                                       0.058], 0.2),
        "inconclusive": S.tost_paired([0.05, -0.3, 0.2, 0.1], 0.2),
    }
    for want, r in cases.items():
        check(r["outcome"] == want, f"label {want}: got {r['outcome']}")
        check(all(k in r for k in FIELDS), f"label {want}: missing fields {[k for k in FIELDS if k not in r]}")
    check(cases["inconclusive"]["interval90"] == [-math.inf, math.inf], "n = 4: no exact 90% HL limit (infinite)")
    notes["labels"] = {k: v["outcome"] for k, v in cases.items()}


def edges():
    for bad in (0, -0.1, float("nan"), float("inf"), "0.2"):
        try:
            S.tost_paired(PAIRED, bad)
            check(False, f"margin {bad!r} accepted")
        except ValueError:
            pass
    try:
        S.tost_correlation(0.1, 50, 1.0)
        check(False, "correlation margin 1 accepted")
    except ValueError:
        pass
    for r_, n in ((0.2, 3), (1.0, 50), (-1.0, 50)):
        got = S.tost_correlation(r_, n, 0.2)
        check(math.isnan(got["estimate"]) and got["outcome"] == "inconclusive" and got.get("reason"),
              f"correlation r {r_} n {n} not estimable: {got}")
    got = S.tost_proportions(3, 0, 4, 10, 0.1)
    check(math.isnan(got["estimate"]) and got["outcome"] == "inconclusive", f"empty arm: {got}")
    check(S.equivalence_outcome(False, False, 0.2) == "inconclusive", "outcome rule")


def main(argv):
    for step in (paired_location, correlation, proportions, labels, edges):
        step()
    if "--evidence" in argv:
        ev = Path(argv[argv.index("--evidence") + 1])
        ev.parent.mkdir(parents=True, exist_ok=True)
        ev.write_text(json.dumps({"schema": "midigenesis.r6.tost_selftest.v1", "notes": notes, "failures": failures},
                                 indent=2, default=str) + "\n", encoding="utf-8")
    if failures:
        print(f"r6_stats_tost: {len(failures)} failure(s)")
        return 1
    print(f"r6_stats_tost: OK (4 of 4 labels, {len(notes)} reference groups)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
