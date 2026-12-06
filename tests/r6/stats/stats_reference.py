"""Reference values for the 20 validated statistics methods (MG-721, R6-127).

  python -I tests/r6/stats/stats_reference.py [--write | --check]

Writes tests/r6/stats/reference/<id>.json, one file per VALIDATED_METHODS id. Every expected value is either a
published worked example (cited in the case) or computed here by separate means: exact enumeration (binomial,
hypergeometric, every sign pattern, every bootstrap resample), the definitions written out directly, and numerical
integration for the t distribution. Nothing is imported from scripts/experiments (governance.r6_stats_reference_values
checks this), so a bug in the package cannot reappear in its own reference. Standard library only.
Without an option it prints a one-line summary per file; --check exits 1 when a committed file differs.
"""
import itertools
import json
import math
import sys
from fractions import Fraction
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / "reference"
ENUM = "tests/r6/stats/stats_reference.py (enumeration)"


# ------------------------------------------------------------------------------------------------ small definitions

def median(v):
    v = sorted(v)
    n = len(v)
    return v[n // 2] if n % 2 else (v[n // 2 - 1] + v[n // 2]) / 2


def midranks(v):
    order = sorted(range(len(v)), key=lambda i: v[i])
    ranks, i = [0.0] * len(v), 0
    while i < len(v):
        j = i
        while j + 1 < len(v) and v[order[j + 1]] == v[order[i]]:
            j += 1
        for t in range(i, j + 1):
            ranks[order[t]] = (i + j) / 2 + 1
        i = j + 1
    return ranks


def two_sided(probs, observed):
    """Outcomes no more likely than the observed one (relative tolerance 1e-7)."""
    p_obs = probs[observed]
    return min(1.0, float(sum(p for p in probs.values() if p <= p_obs * Fraction(10000001, 10000000))))


def tails(probs, observed):
    return {"p_two_sided": two_sided(probs, observed),
            "p_greater": float(sum(p for x, p in probs.items() if x >= observed)),
            "p_less": float(sum(p for x, p in probs.items() if x <= observed))}


def binomial_probs(n, p):
    p = Fraction(p).limit_denominator(10 ** 9)
    return {i: math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(n + 1)}


def signed_rank_dist(diffs):
    """Exact distribution of W+ (with midranks) over all 2^n sign patterns of the non-zero differences."""
    d = [x for x in diffs if x != 0]
    ranks = midranks([abs(x) for x in d])
    obs = sum(r for r, x in zip(ranks, d) if x > 0)
    dist = {}
    for signs in itertools.product((0, 1), repeat=len(d)):
        w = sum(r for r, s in zip(ranks, signs) if s)
        dist[w] = dist.get(w, Fraction(0)) + Fraction(1, 2 ** len(d))
    return dist, obs


def wilcoxon(diffs):
    dist, obs = signed_rank_dist(diffs)
    le = float(sum(p for w, p in dist.items() if w <= obs + 1e-9))
    ge = float(sum(p for w, p in dist.items() if w >= obs - 1e-9))
    return {"w_plus": obs, "p_two_sided": min(1.0, 2 * min(le, ge)), "p_greater": ge, "p_less": le}


def t_density(x, df):
    c = math.exp(math.lgamma((df + 1) / 2) - math.lgamma(df / 2)) / math.sqrt(df * math.pi)
    return c * (1 + x * x / df) ** (-(df + 1) / 2)


def t_upper(t, df):
    """P(T >= t) by Simpson integration of the density from |t| to a far point plus the analytic far tail."""
    a, b, steps = abs(t), abs(t) + 200.0, 200000
    h = (b - a) / steps
    s = t_density(a, df) + t_density(b, df) + sum((4 if i % 2 else 2) * t_density(a + i * h, df)
                                                  for i in range(1, steps))
    upper = s * h / 3
    upper += t_density(b, df) * b / df  # the tail beyond b, density ~ x^-(df+1)
    return upper if t >= 0 else 1 - upper


def exact_bootstrap(units):
    """Exact distribution of the mean over all n^n ordered resamples: [[value, probability], ...]."""
    n, dist = len(units), {}
    for idx in itertools.product(range(n), repeat=n):
        m = round(sum(units[i] for i in idx) / n, 12)
        dist[m] = dist.get(m, 0) + 1
    return [[v, c / n ** n] for v, c in sorted(dist.items())]


def exact_cluster_bootstrap(clusters):
    """Exact two-stage distribution of the pooled mean: clusters with replacement, then units inside each drawn
    cluster with replacement."""
    k = len(clusters)
    inner = []  # per cluster: {(sum, count): probability} of one draw of its units
    for c in clusters:
        m, d = len(c), {}
        for idx in itertools.product(range(m), repeat=m):
            key = round(sum(c[i] for i in idx), 12)
            d[key] = d.get(key, 0) + Fraction(1, m ** m)
        inner.append((d, m))
    dist = {}
    for pick in itertools.product(range(k), repeat=k):
        sums = {0.0: Fraction(1)}
        count = 0
        for ci in pick:
            d, m = inner[ci]
            count += m
            nxt = {}
            for s0, p0 in sums.items():
                for s1, p1 in d.items():
                    key = round(s0 + s1, 12)
                    nxt[key] = nxt.get(key, 0) + p0 * p1
            sums = nxt
        for s, p in sums.items():
            v = round(s / count, 12)
            dist[v] = dist.get(v, 0) + p * Fraction(1, k ** k)
    return [[v, float(p)] for v, p in sorted(dist.items())]


def spearman(x, y):
    rx, ry = midranks(x), midranks(y)
    mx, my = sum(rx) / len(rx), sum(ry) / len(ry)
    num = sum((a - mx) * (b - my) for a, b in zip(rx, ry))
    return num / math.sqrt(sum((a - mx) ** 2 for a in rx) * sum((b - my) ** 2 for b in ry))


def kendall_b(x, y):
    nc = nd = tx = ty = 0
    for i in range(len(x)):
        for j in range(i + 1, len(x)):
            dx, dy = x[i] - x[j], y[i] - y[j]
            if dx == 0 and dy == 0:
                continue
            if dx == 0:
                tx += 1
            elif dy == 0:
                ty += 1
            elif dx * dy > 0:
                nc += 1
            else:
                nd += 1
    return (nc - nd) / math.sqrt((nc + nd + tx) * (nc + nd + ty))


def walsh(d):
    return sorted((d[i] + d[j]) / 2 for i in range(len(d)) for j in range(i, len(d)))


def hl_interval(d, level):
    """Exact HL interval (Hollander and Wolfe): C = 1 + largest k with P(T+ <= k) <= alpha / 2 under the no-ties
    null with ranks 1..n."""
    n = len(d)
    dist, _ = signed_rank_dist(list(range(1, n + 1)))  # ranks 1..n, all positive: the null of T+
    alpha2 = (1 - level) / 2
    c = 0
    for k in range(n * (n + 1) // 2 + 1):
        if float(sum(p for w, p in dist.items() if w <= k)) <= alpha2 + 1e-12:
            c = k + 1
        else:
            break
    w = walsh(d)
    return [w[c - 1], w[len(w) - c]] if c else None


def icc1(groups):
    k, n = len(groups), sum(len(g) for g in groups)
    grand = sum(sum(g) for g in groups) / n
    msb = sum(len(g) * (sum(g) / len(g) - grand) ** 2 for g in groups) / (k - 1)
    msw = sum((x - sum(g) / len(g)) ** 2 for g in groups for x in g) / (n - k)
    n0 = (n - sum(len(g) ** 2 for g in groups) / n) / (k - 1)
    return (msb - msw) / (msb + (n0 - 1) * msw)


def adjust_holm(p):
    m, order, out, run = len(p), sorted(range(len(p)), key=lambda i: p[i]), [0.0] * len(p), 0.0
    for step, i in enumerate(order):
        run = max(run, min(1.0, (m - step) * p[i]))
        out[i] = run
    rejected = 0
    for step, i in enumerate(order):
        if p[i] <= 0.05 / (m - step):
            rejected += 1
        else:
            break
    return out, rejected


def adjust_bh(p, q=0.05):
    m, order, out, run = len(p), sorted(range(len(p)), key=lambda i: p[i]), [0.0] * len(p), 1.0
    for rank in range(m, 0, -1):
        i = order[rank - 1]
        run = min(run, m * p[i] / rank)
        out[i] = run
    cut = max([r for r in range(1, m + 1) if p[order[r - 1]] <= r * q / m] or [0])
    return out, cut


def wilson_limits(k, n, z=1.959963984540054):
    # roots of (p_hat - p)^2 = z^2 p (1 - p) / n
    a, b, c = 1 + z * z / n, -(2 * k / n + z * z / n), (k / n) ** 2
    disc = math.sqrt(b * b - 4 * a * c)
    return [max(0.0, (-b - disc) / (2 * a)), min(1.0, (-b + disc) / (2 * a))]


def permutation_p(d):
    nz = [abs(x) for x in d if x != 0]
    target, hits = abs(sum(d)), 0
    for signs in itertools.product((1, -1), repeat=len(nz)):
        hits += abs(sum(s * x for s, x in zip(signs, nz))) >= target - 1e-9 * (1 + sum(nz))
    return hits / 2 ** len(nz)


# ---------------------------------------------------------------------------------------------- the reference files

def case(name, args, expect, tolerance=None, source=None, **extra):
    c = {"name": name, "args": args, "expect": expect}
    if tolerance is not None:
        c["tolerance"] = tolerance
    if source:
        c["source"] = source
    c.update(extra)
    return c


def mcnemar_cases():
    out = []
    for b, c in ((9, 2), (5, 5), (0, 7), (12, 3)):
        n = b + c
        probs = binomial_probs(n, Fraction(1, 2))
        le = float(sum(p for i, p in probs.items() if i <= min(b, c)))
        out.append(case(f"b{b}_c{c}_two_sided", {"b": b, "c": c}, {"p": min(1.0, 2 * le)}))
        out.append(case(f"b{b}_c{c}_greater", {"b": b, "c": c, "alternative": "greater"},
                        {"p": float(sum(p for i, p in probs.items() if i >= b))}))
    return out


def binomial_cases():
    return [case(f"k{k}_n{n}_p{p0}", {"k": k, "n": n, "p0": p0}, tails(binomial_probs(n, p0), k))
            for k, n, p0 in ((7, 20, 0.5), (3, 25, 0.05), (18, 20, 0.7), (0, 10, 0.2), (10, 10, 0.5))]


def sign_cases():
    out = []
    for d in ([1, 2, -1, 3, 0, 4, 5, -2, 1], [-1, -2, -3, 1], [0.5] * 6, [1, -1, 0, 0]):
        pos, neg = sum(x > 0 for x in d), sum(x < 0 for x in d)
        n = pos + neg
        r = tails(binomial_probs(n, Fraction(1, 2)), pos) if n else {"p_two_sided": 1.0, "p_greater": 1.0,
                                                                     "p_less": 1.0}
        le, ge = r["p_less"], r["p_greater"]
        out.append(case(f"diffs_{len(d)}_{pos}pos", {"diffs": d},
                        {"n": n, "p_two_sided": min(1.0, 2 * min(le, ge)), "p_greater": ge, "p_less": le}))
    return out


def wilcoxon_cases():
    return [case(f"diffs_{i}", {"diffs": d}, wilcoxon(d)) for i, d in enumerate((
        [1.5, -0.5, 2.0, 3.1, 0.7, -1.2, 2.2, 1.1, 0.9, 1.8],
        [2, 2, -1, 3, 0, 1, 1, -2, 4],                     # ties and a zero
        [-0.3, -1.1, -0.4, -2.0, 0.6, -0.9, -1.5],
        [1, 1, 1, 1]))]


def hl_cases():
    return [case(f"diffs_{i}", {"diffs": d}, {"estimate": median(walsh(d))}) for i, d in enumerate((
        [1.5, -0.5, 2.0, 3.1, 0.7, -1.2, 2.2, 1.1],
        [0, 2, 2, -1, 3, 0, 5],
        [4.0]))]


def percentile_cases():
    units = [0.3, 1.1, 2.0, 2.4, 3.7, 5.2]
    return [case("six_units_mean", {"units": units}, {"estimate": sum(units) / len(units)},
                 exact_distribution=exact_bootstrap(units))]


def cluster_cases():
    clusters = [[0.2, 1.0], [2.5, 3.1], [-0.4, 0.8], [1.7, 4.0]]
    est = sum(x for c in clusters for x in c) / 8
    return [case("four_clusters_of_two_mean", {"clusters": clusters}, {"estimate": est},
                 exact_distribution=exact_cluster_bootstrap(clusters))]


def t_cases():
    sleep = [1.2, 2.4, 1.3, 1.3, 0.0, 1.0, 1.8, 0.8, 4.6, 1.4]
    out = [case("student_sleep_data", {"clusters": [[x] for x in sleep]},
                {"t": 4.0621, "df": 9, "p_two_sided": 0.002833}, tolerance=5e-5,
                source="Student (1908) Biometrika 6:1-25, Cushny-Peebles sleep data, drug 2 minus drug 1; "
                       "paired t = 4.0621, df = 9, p = 0.002833 (R datasets::sleep, t.test(paired = TRUE))")]
    for i, (clusters, mu) in enumerate((([[0.2, 0.5, 0.1], [0.9, 1.4], [0.3, 0.6, 0.8, 0.2], [1.1, 0.7]], 0.0),
                                        ([[-0.5, 0.1], [0.4], [0.2, -0.1, 0.3], [-0.8, -0.2], [0.6, 0.9]], 0.1))):
        means = [sum(c) / len(c) for c in clusters]
        k = len(means)
        m = sum(means) / k
        sd = math.sqrt(sum((x - m) ** 2 for x in means) / (k - 1))
        t = (m - mu) / (sd / math.sqrt(k))
        g = t_upper(t, k - 1)
        out.append(case(f"clusters_{i}", {"clusters": clusters, "mu": mu},
                        {"t": t, "df": k - 1, "p_two_sided": min(1.0, 2 * min(g, 1 - g)), "p_greater": g,
                         "p_less": 1 - g}))
    return out


def holm_cases():
    out = []
    for i, p in enumerate(([0.01, 0.04, 0.03, 0.005], [0.2, 0.001, 0.049, 0.5, 0.012])):
        adj, rej = adjust_holm(p)
        out.append(case(f"family_{i}", {"p": p}, {"adjusted_p": adj, "rejected": rej}))
    return out


BH_1995 = [0.0001, 0.0004, 0.0019, 0.0095, 0.0201, 0.0278, 0.0298, 0.0344, 0.0459, 0.3240, 0.4262, 0.5719, 0.6528,
           0.7590, 1.0000]


def bh_cases():
    out = [case("benjamini_hochberg_1995", {"p": BH_1995}, {"rejected": 4},
                source="Benjamini Y, Hochberg Y (1995) J R Stat Soc B 57:289-300, section 4 (15 p-values from "
                       "Neuhaus et al.): the step-up procedure at q = 0.05 rejects the four smallest")]
    for i, p in enumerate(([0.01, 0.04, 0.03, 0.005], [0.2, 0.001, 0.049, 0.5, 0.012], BH_1995)):
        adj, rej = adjust_bh(p)
        out.append(case(f"family_{i}", {"p": p}, {"adjusted_p": adj, "rejected": rej}))
    return out


def wilson_cases():
    return [case(f"k{k}_n{n}", {"k": k, "n": n}, dict(zip(("low", "high"), wilson_limits(k, n))))
            for k, n in ((81, 263), (15, 148), (0, 20), (20, 20), (40, 80))]


def rule3_cases():
    return [case("zero_in_30", {"events": 0, "n": 30}, {"upper": 0.1}),
            case("zero_in_300", {"events": 0, "n": 300}, {"upper": 0.01}),
            case("events_observed", {"events": 2, "n": 30}, {"upper": None}),
            case("no_units", {"events": 0, "n": 0}, {"upper": None})]


XY = ([1, 2, 3, 4, 5, 6, 7, 8], [2.0, 1.0, 4.0, 3.0, 6.0, 5.0, 8.0, 7.0])
XY_TIES = ([1, 2, 2, 3, 4, 4, 4, 5, 6], [1, 3, 2, 2, 5, 4, 6, 6, 5])


def spearman_cases():
    return [case(n, {"x": x, "y": y}, {"rho": spearman(x, y)}) for n, (x, y) in (("no_ties", XY), ("ties", XY_TIES))]


def kendall_cases():
    return [case(n, {"x": x, "y": y}, {"tau_b": kendall_b(x, y)}) for n, (x, y) in (("no_ties", XY), ("ties", XY_TIES))]


def tost_cases():
    out = []
    for i, (d, m) in enumerate((([0.1, -0.2, 0.05, 0.3, -0.1, 0.15, 0.0, -0.05, 0.2, 0.12, -0.08, 0.04], 0.5),
                                ([1.2, 0.8, 1.5, 0.9, 1.1, 1.4, 0.7, 1.3], 0.5))):
        lo = wilcoxon([x + m for x in d])["p_greater"]
        hi = wilcoxon([x - m for x in d])["p_less"]
        nz = [x for x in d]  # the HL interval uses every finite difference
        out.append(case(f"diffs_{i}_margin_{m}", {"diffs": d, "margin": m},
                        {"p_lower": lo, "p_upper": hi, "p_tost": max(lo, hi), "interval90": hl_interval(nz, 0.90)}))
    return out


def auc_cases():
    out = []
    for i, (h, lo) in enumerate((([3, 5, 7, 9], [1, 4, 5, 6, 2]), ([1.0, 1.0, 2.0], [1.0, 1.0, 0.5]))):
        wins = sum(Fraction(1) if a > b else Fraction(1, 2) if a == b else 0 for a in h for b in lo)
        out.append(case(f"groups_{i}", {"high": h, "low": lo}, {"auc": float(wins / (len(h) * len(lo)))}))
    return out


def permutation_cases():
    exact = [1.5, -0.5, 2.0, 3.1, 0.7, -1.2, 2.2, 1.1, 0.0, 0.9]
    mc = [0.9, -0.4, 1.3, 0.2, -0.8, 1.1, 0.5, -0.3, 0.7, 1.6, -1.0, 0.4, 0.8, -0.2, 1.2, 0.3, -0.6, 0.6]
    return [case("exact_branch", {"diffs": exact}, {"p_two_sided": permutation_p(exact)}),
            case("monte_carlo_branch_18", {"diffs": mc}, {"p_two_sided": permutation_p(mc)}, tolerance=0.01)]


def fisher_probs(a, b, c, d):
    r1, c1, n = a + b, a + c, a + b + c + d
    return {x: Fraction(math.comb(r1, x) * math.comb(n - r1, c1 - x), math.comb(n, c1))
            for x in range(max(0, c1 - (n - r1)), min(r1, c1) + 1)}


def fisher_cases():
    out = [case("fisher_tea_tasting", {"table": [3, 1, 1, 3]},
                {"p_two_sided": 34 / 70, "p_greater": 17 / 70},
                source="Fisher RA (1935) The Design of Experiments, section 2 (lady tasting tea, 8 cups): "
                       "P(3 or 4 right) = 17/70; two-sided 34/70")]
    for t in ((8, 2, 1, 5), (0, 5, 6, 1), (2, 7, 8, 2), (4, 0, 0, 4)):
        out.append(case("table_" + "_".join(map(str, t)), {"table": list(t)}, tails(fisher_probs(*t), t[0])))
    return out


def icc_cases():
    sf = [[9, 2, 5, 8], [6, 1, 3, 2], [8, 4, 6, 8], [7, 1, 2, 6], [10, 5, 6, 9], [6, 2, 4, 7]]
    unbalanced = [[1.0, 1.4, 0.8], [2.1, 2.5], [0.3, 0.9, 0.4, 0.6], [1.8, 1.2]]
    return [case("shrout_fleiss_1979", {"groups": sf}, {"icc": 0.17}, tolerance=0.005,
                 source="Shrout PE, Fleiss JL (1979) Psychol Bull 86:420-428, doi:10.1037/0033-2909.86.2.420, "
                        "Table 2 data, ICC(1,1) = .17"),
            case("shrout_fleiss_1979_enumerated", {"groups": sf}, {"icc": icc1(sf)}),
            case("unbalanced", {"groups": unbalanced}, {"icc": icc1(unbalanced)})]


def kappa_cases():
    out = []
    for i, (r1, r2) in enumerate((("aabbcabcab", "abbbcabcaa"), ("yyyynnnnyy", "yyynnnnyyy"))):
        n, cats = len(r1), sorted(set(r1) | set(r2))
        po = Fraction(sum(x == y for x, y in zip(r1, r2)), n)
        pe = sum(Fraction(r1.count(c), n) * Fraction(r2.count(c), n) for c in cats)
        out.append(case(f"raters_{i}", {"rater1": list(r1), "rater2": list(r2)}, {"kappa": float((po - pe) / (1 - pe))}))
    out.append(case("one_category", {"rater1": ["a"] * 4, "rater2": ["a"] * 4}, {"kappa": None}))
    return out


FILES = {  # id: (package function, tolerance class, cases)
    "exact_mcnemar": ("mcnemar_exact", "closed", mcnemar_cases),
    "exact_binomial": ("binomial_exact", "closed", binomial_cases),
    "sign_test": ("sign_test", "closed", sign_cases),
    "wilcoxon_signed_rank_exact": ("wilcoxon_signed_rank", "closed", wilcoxon_cases),
    "hodges_lehmann": ("hodges_lehmann", "closed", hl_cases),
    "percentile_bootstrap_ci": ("percentile_bootstrap_ci", "resampled", percentile_cases),
    "cluster_bootstrap_ci": ("cluster_bootstrap_ci", "resampled", cluster_cases),
    "cluster_mean_t": ("cluster_mean_t", "closed", t_cases),
    "holm": ("holm", "closed", holm_cases),
    "bh_fdr": ("bh", "closed", bh_cases),
    "wilson_ci": ("wilson", "closed", wilson_cases),
    "rule_of_three": ("rule_of_three", "closed", rule3_cases),
    "spearman": ("spearman", "closed", spearman_cases),
    "kendall_tau_b": ("kendall_tau_b", "closed", kendall_cases),
    "tost": ("tost_paired", "closed", tost_cases),
    "mann_whitney_auc": ("auc_mann_whitney", "closed", auc_cases),
    "permutation_test": ("permutation_test", "resampled", permutation_cases),
    "fisher_exact": ("fisher_exact", "closed", fisher_cases),
    "icc_oneway": ("icc1", "closed", icc_cases),
    "cohen_kappa": ("cohen_kappa", "closed", kappa_cases),
}


def documents():
    docs = {}
    for mid, (fn, tol, make) in FILES.items():
        docs[mid] = {"schema": "mg.stats.reference/1", "id": mid, "function": fn, "tolerance": tol,
                     "source": ENUM + " unless a case names a published source", "cases": make()}
    return docs


def text(doc):
    return json.dumps(doc, indent=1, sort_keys=True) + "\n"


def main(argv):
    docs = documents()
    if "--write" in argv:
        OUT.mkdir(parents=True, exist_ok=True)
        for mid, doc in docs.items():
            (OUT / f"{mid}.json").write_bytes(text(doc).encode("utf-8"))
    stale = [mid for mid, doc in docs.items()
             if not (OUT / f"{mid}.json").is_file() or (OUT / f"{mid}.json").read_bytes() != text(doc).encode("utf-8")]
    for mid, doc in docs.items():
        print(f"{mid}: {len(doc['cases'])} cases{' (differs from the committed file)' if mid in stale else ''}")
    return 1 if "--check" in argv and stale else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
