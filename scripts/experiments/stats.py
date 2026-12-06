"""Statistics for the Round 6 experiments (standard library only).

Same results as the C++ reference include/midigenesis/analysis/paired_stats.h: the bootstrap draws come from a port of
the core's RandomStream (xoshiro256** seeded by splitmix64), so intervals are bit-identical to the C++ ones.
The experiment runner never calls `holm`; Holm runs once, in the evidence pack (R6-090).
"""
import math

MASK64 = (1 << 64) - 1
EXACT_LIMIT = 300            # paired_stats.h kExactLimit
BOOTSTRAP_RESAMPLES = 10000
BOOTSTRAP_SEED = 20261203


def _rotl(x, k):
    return ((x << k) | (x >> (64 - k))) & MASK64


class RandomStream:
    """xoshiro256**, as mg::RandomStream: same seed, same draws."""

    def __init__(self, seed=0):
        self.seed = seed & MASK64
        state, self.s = self.seed, []
        for _ in range(4):  # splitmix64 seeding
            state = (state + 0x9E3779B97F4A7C15) & MASK64
            z = ((state ^ (state >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
            z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
            self.s.append(z ^ (z >> 31))

    def next(self):
        s = self.s
        result = (_rotl((s[1] * 5) & MASK64, 7) * 9) & MASK64
        t = (s[1] << 17) & MASK64
        s[2] ^= s[0]
        s[3] ^= s[1]
        s[1] ^= s[2]
        s[0] ^= s[3]
        s[2] ^= t
        s[3] = _rotl(s[3], 45)
        return result

    def below(self, bound):
        if bound <= 0:
            raise ValueError("RandomStream.below(0)")
        threshold = ((1 << 64) - bound) % bound
        while True:
            r = self.next()
            if r >= threshold:
                return r % bound

    def range(self, lo, hi):
        if hi < lo:
            raise ValueError("RandomStream.range hi < lo")
        return lo + self.below(hi - lo + 1)

    def uniform(self):
        return (self.next() >> 11) * (1.0 / 9007199254740992.0)


def wilson(k, n, z=1.959963984540054):
    """Wilson score interval (Newcombe 1998 method 3); (nan, nan) for n == 0."""
    if n == 0:
        return (float("nan"), float("nan"))
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0.0, c - h), min(1.0, c + h))


def mcnemar_exact(b, c, alternative="two-sided"):
    """Exact McNemar test on the discordant pairs b (favour arm 1) and c (favour arm 2).
    alternative: 'two-sided', 'greater' (b > c) or 'less' (b < c)."""
    n = b + c
    if n == 0:
        return 1.0
    if alternative == "greater":
        return sum(math.comb(n, i) for i in range(b, n + 1)) / 2 ** n
    if alternative == "less":
        return sum(math.comb(n, i) for i in range(0, b + 1)) / 2 ** n
    tail = sum(math.comb(n, i) for i in range(0, min(b, c) + 1)) / 2 ** n
    return min(1.0, 2 * tail)


def quantile7(values, p):
    """Hyndman-Fan type 7 quantile (linear interpolation at (n - 1) p); nan for no values."""
    v = sorted(values)
    if not v:
        return float("nan")
    h = (len(v) - 1.0) * min(1.0, max(0.0, p))
    lo = int(math.floor(h))
    hi = min(lo + 1, len(v) - 1)
    return v[lo] + (h - lo) * (v[hi] - v[lo])


def mean(v):
    v = list(v)
    if not v:
        return float("nan")
    total = 0.0
    for x in v:  # left to right, as std::accumulate
        total += x
    return total / len(v)


def median(v):
    return quantile7(v, 0.5)


def _signed_ranks(diffs):
    """Mid-ranks of the non-zero finite differences (doubled, so they stay integers) and the rank sums."""
    finite = [d for d in diffs if isinstance(d, (int, float)) and math.isfinite(d)]
    non_zero = [float(d) for d in finite if d != 0]
    n = len(non_zero)
    order = sorted(range(n), key=lambda i: abs(non_zero[i]))  # stable, as std::stable_sort
    doubled, tie_corr, ties = [0] * n, 0.0, False
    i = 0
    while i < n:
        j = i
        while j + 1 < n and abs(non_zero[order[j + 1]]) == abs(non_zero[order[i]]):
            j += 1
        if j > i:
            t = float(j - i + 1)
            ties = True
            tie_corr += t * t * t - t
        for k in range(i, j + 1):
            doubled[order[k]] = (i + 1) + (j + 1)
        i = j + 1
    w_plus = w_minus = 0.0
    for k in range(n):
        if non_zero[k] > 0:
            w_plus += doubled[k] / 2.0
        else:
            w_minus += doubled[k] / 2.0
    return {"doubled": doubled, "w_plus": w_plus, "w_minus": w_minus, "pairs": len(finite),
            "zeros": len(finite) - n, "tie_correction": tie_corr, "ties": ties}


def wilcoxon_signed_rank(diffs):
    """Wilcoxon signed-rank test on paired differences: zeros dropped, mid-ranks for ties, exact null distribution
    up to EXACT_LIMIT non-zero pairs, tie- and continuity-corrected normal approximation above.
    p_greater tests that the differences tend to be positive."""
    r = _signed_ranks(diffs)
    n = len(r["doubled"])
    out = {"pairs": r["pairs"], "zeros": r["zeros"], "n": n, "w_plus": r["w_plus"], "w_minus": r["w_minus"],
           "p_two_sided": 1.0, "p_greater": 1.0, "p_less": 1.0, "exact": True, "ties": r["ties"],
           "min_attainable_p": 1.0}
    if n == 0:
        return out
    if n <= EXACT_LIMIT:
        total = sum(r["doubled"])
        dist = [0.0] * (total + 1)  # probability of each doubled W+ value
        dist[0] = 1.0
        reach = 0
        for a in r["doubled"]:
            nxt = [0.0] * (total + 1)
            for v in range(reach + 1):
                if dist[v] != 0.0:
                    nxt[v] += 0.5 * dist[v]
                    nxt[v + a] += 0.5 * dist[v]
            reach += a
            dist = nxt
        w = int(round(2.0 * r["w_plus"]))
        le = ge = 0.0
        for v in range(total + 1):
            if v <= w:
                le += dist[v]
            if v >= w:
                ge += dist[v]
        out.update(p_two_sided=min(1.0, 2.0 * min(le, ge)), p_greater=min(1.0, ge), p_less=min(1.0, le),
                   min_attainable_p=min(1.0, 2.0 * math.ldexp(1.0, -n)))
        return out
    nn = float(n)
    mu = nn * (nn + 1) / 4.0
    var = nn * (nn + 1) * (2 * nn + 1) / 24.0 - r["tie_correction"] / 48.0
    dev = r["w_plus"] - mu
    cc = 0.5 if dev > 0 else (-0.5 if dev < 0 else 0.0)
    sd = math.sqrt(var) if var > 0 else None
    z = (dev - cc) / sd if sd else 0.0
    zg = (dev - 0.5) / sd if sd else 0.0  # one-sided: continuity correction toward the null
    zl = (dev + 0.5) / sd if sd else 0.0
    out.update(exact=False, p_two_sided=min(1.0, math.erfc(abs(z) / math.sqrt(2.0))),
               p_greater=min(1.0, 0.5 * math.erfc(zg / math.sqrt(2.0))),
               p_less=min(1.0, 0.5 * math.erfc(-zl / math.sqrt(2.0))), min_attainable_p=0.0)
    return out


def rank_biserial(result_or_diffs):
    """(W+ - W-) / (W+ + W-), 0 without a non-zero difference; takes a wilcoxon result or the differences."""
    r = result_or_diffs if isinstance(result_or_diffs, dict) else _signed_ranks(result_or_diffs)
    t = r["w_plus"] + r["w_minus"]
    return (r["w_plus"] - r["w_minus"]) / t if t > 0 else 0.0


def bootstrap_rank_biserial(diffs, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Percentile bootstrap of the rank-biserial r over resampled pairs; resamples without a non-zero difference
    give r = 0 and are counted as degenerate."""
    d = [float(x) for x in diffs if math.isfinite(x)]
    est = rank_biserial(d)
    out = {"estimate": est, "low": est, "high": est, "level": level, "resamples": 0, "degenerate": 0, "seed": seed}
    if not d or resamples < 1:
        return out
    rng = RandomStream(seed)
    rs = []
    for _ in range(resamples):
        sample = [d[rng.range(0, len(d) - 1)] for _ in range(len(d))]
        if not any(x != 0.0 for x in sample):
            out["degenerate"] += 1
        rs.append(rank_biserial(sample))
    tail = (1.0 - level) / 2.0
    out.update(resamples=resamples, low=quantile7(rs, tail), high=quantile7(rs, 1.0 - tail))
    return out


def holm(cells, alpha=0.05):
    """Holm step-down over a fixed family. cells: (id, p or None); None means not run and counts as p = 1.
    Returns {id, p, run, adjusted_p, rejected} in input order; equal p keep their input order."""
    out = [{"id": cid, "p": min(1.0, max(0.0, float(p))) if p is not None else 1.0, "run": p is not None,
            "adjusted_p": 1.0, "rejected": False} for cid, p in cells]
    m = len(out)
    running, stopped = 0.0, False
    for step, i in enumerate(sorted(range(m), key=lambda i: out[i]["p"])):
        k = float(m - step)
        running = max(running, min(1.0, k * out[i]["p"]))
        out[i]["adjusted_p"] = running
        if not stopped and out[i]["run"] and out[i]["p"] <= alpha / k:
            out[i]["rejected"] = True
        else:
            stopped = True
    return out


def bootstrap_ci(values, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Percentile bootstrap interval of stat over independent units; (nan, nan) without units."""
    v = list(values)
    n = len(v)
    if n == 0:
        return (float("nan"), float("nan"))
    rng = RandomStream(seed)
    stats = [stat([v[rng.range(0, n - 1)] for _ in range(n)]) for _ in range(resamples)]
    tail = (1.0 - level) / 2.0
    return (quantile7(stats, tail), quantile7(stats, 1.0 - tail))


def _ranks(xs):
    order = sorted(range(len(xs)), key=lambda i: xs[i])
    r = [0.0] * len(xs)
    i = 0
    while i < len(xs):
        j = i
        while j + 1 < len(xs) and xs[order[j + 1]] == xs[order[i]]:
            j += 1
        for k in range(i, j + 1):
            r[order[k]] = (i + j) / 2 + 1
        i = j + 1
    return r


def spearman(x, y):
    """Spearman rho (Pearson correlation of mid-ranks); nan when the lengths differ or a side is constant."""
    if len(x) != len(y) or len(set(x)) < 2 or len(set(y)) < 2:
        return float("nan")
    rx, ry = _ranks(x), _ranks(y)
    mx, my = sum(rx) / len(rx), sum(ry) / len(ry)
    num = sum((a - mx) * (b - my) for a, b in zip(rx, ry))
    return num / math.sqrt(sum((a - mx) ** 2 for a in rx) * sum((b - my) ** 2 for b in ry))


def spearman_bootstrap_ci(x, y, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Spearman rho with a percentile bootstrap over (x, y) pairs; resamples with an undefined rho are dropped
    and counted."""
    n = len(x)
    out = {"estimate": spearman(x, y), "low": float("nan"), "high": float("nan"), "resamples": resamples,
           "undefined": 0}
    if n == 0:
        return out
    rng = RandomStream(seed)
    rs = []
    for _ in range(resamples):
        idx = [rng.range(0, n - 1) for _ in range(n)]
        r = spearman([x[i] for i in idx], [y[i] for i in idx])
        if math.isnan(r):
            out["undefined"] += 1
        else:
            rs.append(r)
    if rs:
        tail = (1.0 - level) / 2.0
        out.update(low=quantile7(rs, tail), high=quantile7(rs, 1.0 - tail))
    return out


def kendall_tau_b(x, y):
    conc = disc = tx = ty = 0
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
                conc += 1
            else:
                disc += 1
    den = math.sqrt((conc + disc + tx) * (conc + disc + ty))
    return (conc - disc) / den if den else float("nan")


# ---------------------------------------------------------------------------------------------------------------------
# Power and minimum detectable effect (MG-705, R6-121; Faul et al. 2007, doi:10.3758/BF03193146; Gelman and Carlin
# 2014, doi:10.1177/1745691614551642). Every power figure calls this package's own tests (wilcoxon_signed_rank,
# mcnemar_exact, wilson); nothing here is a second test. Random draws use random.Random(seed), passed explicitly.
# ---------------------------------------------------------------------------------------------------------------------
import random
import re
import sys

POWER_SEED = 20261203
POWER_REPS = 10000
POWER_TARGET = 0.8
DEFAULT_ICC = 0.3  # conservative default when an entry declares none


def _phi(x):
    return 0.5 * math.erfc(-x / math.sqrt(2.0))


def _phi_inv(p):
    """Standard normal quantile by bisection on _phi (|error| < 1e-12)."""
    lo, hi = -40.0, 40.0
    for _ in range(200):
        mid = (lo + hi) / 2
        if _phi(mid) < p:
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2


def design_effect(cluster_size, icc=DEFAULT_ICC):
    """Kish design effect 1 + (m - 1) ICC for clusters of size m."""
    return 1.0 + (cluster_size - 1) * icc


def effective_n(units, cluster_size=1, icc=DEFAULT_ICC):
    return units / design_effect(cluster_size, icc)


def _mc(hits, reps):
    p = hits / reps
    return {"power": p, "mc_se": math.sqrt(p * (1 - p) / reps), "reps": reps}


def _wilcoxon_critical(n, alpha):
    """Smallest W+ whose one-sided package p (p_greater) is <= alpha for n untied non-zero pairs, found by bisection
    over W+ (p_greater falls as W+ grows); None when no W+ reaches alpha."""
    def p_at(w):  # a difference vector with ranks 1..n whose positive ranks sum to w (greedy from the largest)
        signs, left = [-1] * n, w
        for r in range(n, 0, -1):
            if r <= left:
                signs[r - 1], left = 1, left - r
        return wilcoxon_signed_rank([s * r for s, r in zip(signs, range(1, n + 1))])["p_greater"]
    lo, hi = 0, n * (n + 1) // 2
    if p_at(hi) > alpha:
        return None
    while lo < hi:
        mid = (lo + hi) // 2
        if p_at(mid) <= alpha:
            hi = mid
        else:
            lo = mid + 1
    return lo


def power_wilcoxon(n, effect, alpha=0.05, reps=POWER_REPS, seed=POWER_SEED, rng=None):
    """Power of the package's one-sided Wilcoxon signed-rank test (p_greater <= alpha) for n pairs whose differences
    are N(effect, 1) (effect = standardised paired shift, mean difference / SD of differences), by seeded simulation.
    Also returns the equivalent probability of a positive difference Phi(effect)."""
    rng = rng or random.Random(seed)
    crit = _wilcoxon_critical(n, alpha)
    hits = 0
    for _ in range(reps):
        d = [rng.gauss(effect, 1.0) for _ in range(n)]
        if crit is None:
            continue
        r = _signed_ranks(d)  # the package's ranking; untied continuous draws, so p depends on W+ only
        if r["ties"] or r["zeros"]:
            hits += wilcoxon_signed_rank(d)["p_greater"] <= alpha
        else:
            hits += r["w_plus"] >= crit
    out = _mc(hits, reps)
    out.update(test="wilcoxon_signed_rank", n=n, effect=effect, prob_positive=_phi(effect), alpha=alpha, seed=seed)
    return out


def power_sign(n, effect, alpha=0.05, reps=POWER_REPS, seed=POWER_SEED, rng=None):
    """Power of the one-sided sign test (the package's exact McNemar on positive vs negative differences) for n pairs
    with N(effect, 1) differences, by seeded simulation."""
    rng = rng or random.Random(seed)
    hits = 0
    for _ in range(reps):
        d = [rng.gauss(effect, 1.0) for _ in range(n)]
        pos = sum(1 for x in d if x > 0)
        neg = sum(1 for x in d if x < 0)
        hits += mcnemar_exact(pos, neg, "greater") <= alpha
    out = _mc(hits, reps)
    out.update(test="sign", n=n, effect=effect, prob_positive=_phi(effect), alpha=alpha, seed=seed)
    return out


def power_mcnemar(n, p_b, p_c, alpha=0.05, alternative="greater"):
    """Exact power of the package's exact McNemar test for n pairs with discordant probabilities p_b (favour arm 1)
    and p_c (favour arm 2), by enumeration over the discordant counts."""
    pd = p_b + p_c
    q = p_b / pd if pd > 0 else 0.5
    total = 0.0
    for d in range(n + 1):
        pdisc = math.comb(n, d) * pd ** d * (1 - pd) ** (n - d)
        if pdisc == 0.0:
            continue
        for b in range(d + 1):
            if mcnemar_exact(b, d - b, alternative) <= alpha:
                total += pdisc * math.comb(d, b) * q ** b * (1 - q) ** (d - b)
    return {"test": "mcnemar_exact", "power": min(1.0, total), "n": n, "p_b": p_b, "p_c": p_c, "alpha": alpha}


def wilson_halfwidth(n, p, z=1.959963984540054):
    """Half-width of the package's Wilson interval at observed proportion p with n units."""
    lo, hi = wilson(p * n, n, z)
    return (hi - lo) / 2


def newcombe_halfwidth(n1, p1, n2, p2, z=1.959963984540054):
    """Half-width of Newcombe's hybrid score interval (1998, method 10) for p1 - p2 from the package's Wilson limits."""
    l1, u1 = wilson(p1 * n1, n1, z)
    l2, u2 = wilson(p2 * n2, n2, z)
    lower = math.sqrt((p1 - l1) ** 2 + (u2 - p2) ** 2)
    upper = math.sqrt((u1 - p1) ** 2 + (p2 - l2) ** 2)
    return (lower + upper) / 2


def spearman_halfwidth(n, rho, level=0.95):
    """Expected half-width of the Fisher-z interval of Spearman rho with the Bonett-Wright (2000) standard error."""
    if n <= 3:
        return float("nan")
    z = math.atanh(max(-0.999999, min(0.999999, rho)))
    se = math.sqrt((1 + rho * rho / 2) / (n - 3))
    c = _phi_inv(1 - (1 - level) / 2)
    return (math.tanh(z + c * se) - math.tanh(z - c * se)) / 2


def power_tost(n, margin, effect=0.0, sd=1.0, alpha=0.05):
    """Power of two one-sided tests for equivalence within +/- margin on n paired differences (normal theory, known
    sd): P(both one-sided tests reject) = Phi((margin - effect)/se - z) + Phi((margin + effect)/se - z) - 1."""
    se = sd / math.sqrt(n)
    z = _phi_inv(1 - alpha)
    return {"test": "tost", "power": max(0.0, _phi((margin - effect) / se - z) + _phi((margin + effect) / se - z) - 1),
            "n": n, "margin": margin, "effect": effect, "alpha": alpha}


def retrodesign(true_effect, se, alpha=0.05):
    """Gelman and Carlin (2014) design analysis for a two-sided z test: power, type S (wrong sign given significance)
    and type M (expected exaggeration ratio given significance), in closed form."""
    z = _phi_inv(1 - alpha / 2)
    lam = true_effect / se
    p_hi = 1 - _phi(z - lam)
    p_lo = _phi(-z - lam)
    power = p_hi + p_lo
    pdf = lambda x: math.exp(-x * x / 2) / math.sqrt(2 * math.pi)
    # E[|X|; |X| > z se] for X ~ N(D, se), from the truncated normal means
    e_abs = (true_effect * p_hi + se * pdf(z - lam)) + (-true_effect * p_lo + se * pdf(-z - lam))
    type_s = p_lo / power if true_effect >= 0 else p_hi / power
    type_m = e_abs / (power * abs(true_effect)) if true_effect != 0 else float("inf")
    return {"power": power, "type_s": type_s, "type_m": type_m, "true_effect": true_effect, "se": se, "alpha": alpha}


def n_for_power(power_of_n, target=POWER_TARGET, n_max=5000):
    """Smallest n in 2..n_max with power_of_n(n) >= target (bisection; power taken as monotone in n); None if none."""
    lo, hi = 2, n_max
    if power_of_n(hi) < target:
        return None
    while lo < hi:
        mid = (lo + hi) // 2
        if power_of_n(mid) >= target:
            hi = mid
        else:
            lo = mid + 1
    return lo


def mde(power_of_effect, target=POWER_TARGET, lo=0.0, hi=5.0, tol=0.005):
    """Smallest effect in [lo, hi] with power >= target (bisection to tol); None when hi does not reach it."""
    if power_of_effect(hi) < target:
        return None
    while hi - lo > tol:
        mid = (lo + hi) / 2
        if power_of_effect(mid) >= target:
            hi = mid
        else:
            lo = mid
    return hi


# ---- sizing an experiment entry (`python -I scripts/experiments/stats.py E-NN`) ----
SIZED_KINDS = ("wilcoxon_signed_rank", "sign", "mcnemar_exact")


def _num(pattern, text, cast=float):
    m = re.search(pattern, text)
    return cast(m.group(1)) if m else None


def size_entry(units_text, reps=POWER_REPS, seed=POWER_SEED, searches=True):
    """Reads an entry's "Units, sample size and power or precision" field and sizes its primary test.
    kind: census (no inferential test), precision-only (labelled, with a target half-width), wilcoxon_signed_rank,
    sign or mcnemar_exact (sized: power at the frozen n, the n for power 0.8 and the MDE at the frozen n, all at the
    declared one-sided family alpha), or not_sized (the calculator cannot read the design; nothing is claimed).
    A declared ICC (`ICC x`) with a cluster size (`cluster size m = k`) turns n into the design-effect-adjusted effective n."""
    t = " ".join((units_text or "").split())
    low = t.lower()
    out = {"kind": "not_sized", "text": t, "target_power": POWER_TARGET}
    if "precision-only" in low:
        out.update(kind="precision-only", half_width=_num(r"half-width\s*(?:<=|of|is)?\s*([0-9]*\.?[0-9]+)", low))
        if out["half_width"] is not None:
            return out
        # The label without a target half-width does not count: size the entry as if unlabelled.
        out.update(kind="not_sized", label_problem="precision-only without a target half-width")
        low = low.replace("precision-only", "")
    if "no inferential test" in low or "descriptive census" in low:
        out["kind"] = "census"
        return out
    n = _num(r"\bn = (\d+)", t, int)
    alpha = _num(r"one-sided alpha ([0-9]*\.?[0-9]+)", low)
    if "wilcoxon signed-rank" in low:
        kind, effect = "wilcoxon_signed_rank", _num(r"\bd ([0-9]*\.?[0-9]+)", t)
    elif "sign test" in low:
        kind, effect = "sign", _num(r"\bd ([0-9]*\.?[0-9]+)", t)
    elif "mcnemar" in low:
        kind, effect = "mcnemar_exact", None
    else:
        return out
    if n is None:
        out["problem"] = "no n found"
        return out
    if alpha is None:  # default when the entry does not state it
        alpha = 0.05
        out["alpha_default"] = True
    icc = _num(r"\bicc ([0-9]*\.?[0-9]+)", low)
    m = _num(r"cluster size (?:m = )?(\d+)", low, int)  # a bare "m = 17" is the Holm family size, not a cluster
    n_eff = n
    if m and m > 1:
        icc = DEFAULT_ICC if icc is None else icc
        n_eff = max(2, math.floor(effective_n(n, m, icc) + 1e-9))  # floor, robust to 49.999...
        out.update(cluster_size=m, icc=icc, effective_n=n_eff)
    out.update(kind=kind, n=n, alpha=alpha)
    if kind == "mcnemar_exact":
        p_b, p_c = _num(r"p_b ([0-9]*\.?[0-9]+)", low), _num(r"p_c ([0-9]*\.?[0-9]+)", low)
        if p_b is None or p_c is None:
            out.update(kind="not_sized", problem="McNemar without p_b and p_c")
            return out
        f = lambda k: power_mcnemar(k, p_b, p_c, alpha)["power"]
        out.update(p_b=p_b, p_c=p_c, power=f(n_eff), mde=None,
                   n_for_power=n_for_power(f, n_max=2000) if searches else None)
        return out
    if effect is None:
        out.update(kind="not_sized", problem="no effect of interest (d) found")
        return out
    sim = power_wilcoxon if kind == "wilcoxon_signed_rank" else power_sign
    at = sim(n_eff, effect, alpha, reps=reps, seed=seed)
    small = max(1000, reps // 5)  # searches use fewer replications; the reported power uses the full count
    out.update(effect=effect, prob_positive=at["prob_positive"], power=at["power"], mc_se=at["mc_se"], reps=reps,
               seed=seed, n_for_power=None, mde=None)
    if searches:  # the freeze gate needs only the power at n
        out.update(search_reps=small,
                   n_for_power=n_for_power(lambda k: sim(k, effect, alpha, reps=small, seed=seed)["power"], n_max=1000),
                   mde=mde(lambda d: sim(n_eff, d, alpha, reps=small, seed=seed)["power"]))
    return out


def freeze_problem(sizing):
    """The refusal text for freezing an entry, or None: a sized entry below POWER_TARGET needs the precision-only
    label with a target half-width."""
    if sizing["kind"] in SIZED_KINDS and sizing.get("power", 1.0) < POWER_TARGET:
        note = f" ({sizing['label_problem']})" if sizing.get("label_problem") else ""
        return (f"power {sizing['power']:.3f} < {POWER_TARGET} at n = {sizing['n']}{note}: label the entry "
                "precision-only with a target half-width, or raise n")
    return None


def main(argv=None):
    import argparse
    import json
    from pathlib import Path
    ap = argparse.ArgumentParser(prog="stats.py", description="Power and MDE of a Round 6 experiment entry")
    ap.add_argument("entry")
    ap.add_argument("--root")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import freeze
    root = Path(a.root).resolve() if a.root else Path(__file__).resolve().parents[2]
    digits = a.entry.upper().lstrip("E").lstrip("-")
    if not digits.isdigit():
        print(f"error: entry id {a.entry!r} is not E-NN", file=sys.stderr)
        return 2
    eid = f"E{int(digits):02d}"
    entries, _ = freeze.load(root)
    if eid not in entries:
        print(f"error: no entry {eid}", file=sys.stderr)
        return 2
    s = size_entry(entries[eid].fields.get("Units, sample size and power or precision", ""))
    s["entry"] = eid
    s["freeze_problem"] = freeze_problem(s)
    if a.json:
        print(json.dumps(s, indent=2, sort_keys=True))
        return 0
    print(f"{eid}: {s['kind']}")
    for k in ("n", "effective_n", "alpha", "effect", "prob_positive", "power", "mc_se", "n_for_power", "mde",
              "half_width", "problem", "label_problem"):
        if s.get(k) is not None:
            print(f"  {k}: {s[k]:.4g}" if isinstance(s[k], float) else f"  {k}: {s[k]}")
    print(f"  freeze: {'refused: ' + s['freeze_problem'] if s['freeze_problem'] else 'ok'}")
    return 0


# ---------------------------------------------------------------------------------------------------------- call log
# MG-706: the runner copies CALLS into attempts.jsonl (`stats` lines) so the deviation report can compare the methods
# an analysis called with the entry's methods and fallback. Only the outermost call of a logged method is recorded
# (bootstrap_ci inside spearman_bootstrap_ci is not); descriptive helpers (mean, median, quantile7, rank_biserial)
# are not methods and are not logged. The power and MDE functions (MG-705) are sizing, not analysis: the tests they
# simulate run without logging. Results are unchanged.
CALLS = []
LOGGED_METHODS = {"wilson": "wilson_ci", "mcnemar_exact": "exact_mcnemar",
                  "wilcoxon_signed_rank": "wilcoxon_signed_rank_exact", "bootstrap_ci": "percentile_bootstrap_ci",
                  "bootstrap_rank_biserial": "percentile_bootstrap_ci", "spearman": "spearman",
                  "spearman_bootstrap_ci": "percentile_bootstrap_ci", "kendall_tau_b": "kendall_tau_b", "holm": "holm"}
_depth = [0]


def _logged(fn, method):
    def call(*args, **kwargs):
        if _depth[0] == 0:
            CALLS.append({"function": fn.__name__, "method": method})
        _depth[0] += 1
        try:
            return fn(*args, **kwargs)
        finally:
            _depth[0] -= 1
    call.__name__, call.__doc__ = fn.__name__, fn.__doc__
    return call


def _quiet(fn):
    def call(*args, **kwargs):
        _depth[0] += 1
        try:
            return fn(*args, **kwargs)
        finally:
            _depth[0] -= 1
    call.__name__, call.__doc__ = fn.__name__, fn.__doc__
    return call


for _name, _method in LOGGED_METHODS.items():
    globals()[_name] = _logged(globals()[_name], _method)
for _name in ("power_wilcoxon", "power_sign", "power_mcnemar", "power_tost", "wilson_halfwidth", "newcombe_halfwidth",
              "spearman_halfwidth", "retrodesign", "n_for_power", "mde", "size_entry"):
    globals()[_name] = _quiet(globals()[_name])


if __name__ == "__main__":
    sys.exit(main())
