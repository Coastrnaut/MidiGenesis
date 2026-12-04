"""MG-666 (R6-002) Round 6 statistics package (standard library only; `python -I`).

Reference semantics: include/midigenesis/analysis/paired_stats.h (MG-285). Started from a copy of
docs/lab/paper/exp/stats.py (copied, never imported) and aligned to paired_stats.h; README.md lists every difference.
The seeded resampling uses the core's RandomStream algorithm (xoshiro256** seeded by splitmix64, rejection sampling in
`below`), so bootstrap intervals are bit-identical to the C++ ones. Later features (R6-121, R6-127) extend this package.

The R6-002 runner never calls `holm`: Holm runs once, in the evidence pack (R6-090).
"""
import math

MASK64 = (1 << 64) - 1
EXACT_LIMIT = 300            # paired_stats.h kExactLimit
BOOTSTRAP_RESAMPLES = 10000  # experiments-r6.md conventions
BOOTSTRAP_SEED = 20261203

__all__ = [
    "RandomStream", "wilson", "quantile7", "wilcoxon_signed_rank", "rank_biserial", "bootstrap_rank_biserial",
    "holm", "bootstrap_ci", "mcnemar_exact", "spearman", "spearman_bootstrap_ci", "kendall_tau_b", "mean", "median",
    "EXACT_LIMIT", "BOOTSTRAP_RESAMPLES", "BOOTSTRAP_SEED",
]


# ---------------------------------------------------------------------------------------------------------------------
# Random stream (port of src/core/random.cpp)

def _splitmix64(state):
    state = (state + 0x9E3779B97F4A7C15) & MASK64
    z = state
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK64
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK64
    return state, z ^ (z >> 31)


def _rotl(x, k):
    return ((x << k) | (x >> (64 - k))) & MASK64


class RandomStream:
    """xoshiro256** as mg::RandomStream: same seed, same draws."""

    def __init__(self, seed=0):
        self.seed = seed & MASK64
        st = self.seed
        self.s = []
        for _ in range(4):
            st, v = _splitmix64(st)
            self.s.append(v)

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


# ---------------------------------------------------------------------------------------------------------------------
# Proportions

def wilson(k, n, z=1.959963984540054):
    """Wilson score interval (Wilson 1927; Newcombe 1998 method 3). (nan, nan) for n == 0."""
    if n == 0:
        return (float("nan"), float("nan"))
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0.0, c - h), min(1.0, c + h))


def mcnemar_exact(b, c, alternative="two-sided"):
    """Exact McNemar (binomial on the discordant pairs). b favours arm 1, c favours arm 2.
    alternative: 'two-sided', 'greater' (b > c), 'less' (b < c)."""
    n = b + c
    if n == 0:
        return 1.0
    if alternative == "greater":
        return sum(math.comb(n, i) for i in range(b, n + 1)) / 2 ** n
    if alternative == "less":
        return sum(math.comb(n, i) for i in range(0, b + 1)) / 2 ** n
    k = min(b, c)
    tail = sum(math.comb(n, i) for i in range(0, k + 1)) / 2 ** n
    return min(1.0, 2 * tail)


# ---------------------------------------------------------------------------------------------------------------------
# Quantiles, means

def quantile7(values, p):
    """Hyndman-Fan definition 7 (linear interpolation at (n - 1) p); nan for an empty list."""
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
    for x in v:  # left-to-right accumulation as std::accumulate
        total += x
    return total / len(v)


def median(v):
    return quantile7(v, 0.5)


# ---------------------------------------------------------------------------------------------------------------------
# Wilcoxon signed-rank (paired_stats.cpp semantics)

def _rank(diffs):
    finite = [d for d in diffs if isinstance(d, (int, float)) and math.isfinite(d)]
    non_zero = [float(d) for d in finite if d != 0]
    zeros = len(finite) - len(non_zero)
    n = len(non_zero)
    order = sorted(range(n), key=lambda i: abs(non_zero[i]))  # stable, as std::stable_sort
    doubled = [0] * n
    tie_corr = 0.0
    ties = False
    i = 0
    while i < n:
        j = i
        while j + 1 < n and abs(non_zero[order[j + 1]]) == abs(non_zero[order[i]]):
            j += 1
        d2 = (i + 1) + (j + 1)
        t = float(j - i + 1)
        if j > i:
            ties = True
            tie_corr += t * t * t - t
        for k in range(i, j + 1):
            doubled[order[k]] = d2
        i = j + 1
    w_plus = 0.0
    w_minus = 0.0
    for k in range(n):
        rk = doubled[k] / 2.0
        if non_zero[k] > 0:
            w_plus += rk
        else:
            w_minus += rk
    return {"non_zero": non_zero, "doubled": doubled, "w_plus": w_plus, "w_minus": w_minus, "pairs": len(finite),
            "zeros": zeros, "tie_correction": tie_corr, "ties": ties}


def wilcoxon_signed_rank(diffs):
    """Wilcoxon signed-rank test on paired differences.

    Zero differences dropped, mid-ranks for ties, exact conditional null distribution of the doubled ranks up to
    EXACT_LIMIT non-zero pairs, tie- and continuity-corrected normal approximation above (paired_stats.h).
    Returns pairs, zeros, n, w_plus, w_minus, p_two_sided, p_greater (H1: differences tend to be positive), p_less,
    exact, ties, min_attainable_p (two-sided, exact only)."""
    r = _rank(diffs)
    n = len(r["non_zero"])
    out = {"pairs": r["pairs"], "zeros": r["zeros"], "n": n, "w_plus": r["w_plus"], "w_minus": r["w_minus"],
           "p_two_sided": 1.0, "p_greater": 1.0, "p_less": 1.0, "exact": True, "ties": r["ties"],
           "min_attainable_p": 1.0}
    if n == 0:
        return out
    if n <= EXACT_LIMIT:
        total = sum(r["doubled"])
        dp = [0.0] * (total + 1)
        dp[0] = 1.0
        reach = 0
        for a in r["doubled"]:
            nxt = [0.0] * (total + 1)
            for v in range(reach + 1):
                p = dp[v]
                if p == 0.0:
                    continue
                nxt[v] += 0.5 * p
                nxt[v + a] += 0.5 * p
            reach += a
            dp = nxt
        w = int(round(2.0 * r["w_plus"]))
        le = 0.0
        ge = 0.0
        for v in range(total + 1):
            if v <= w:
                le += dp[v]
            if v >= w:
                ge += dp[v]
        out["exact"] = True
        out["p_two_sided"] = min(1.0, 2.0 * min(le, ge))
        out["p_greater"] = min(1.0, ge)
        out["p_less"] = min(1.0, le)
        out["min_attainable_p"] = min(1.0, 2.0 * math.ldexp(1.0, -n))
    else:
        nn = float(n)
        mu = nn * (nn + 1) / 4.0
        var = nn * (nn + 1) * (2 * nn + 1) / 24.0 - r["tie_correction"] / 48.0
        dev = r["w_plus"] - mu
        cc = 0.5 if dev > 0 else (-0.5 if dev < 0 else 0.0)
        z = (dev - cc) / math.sqrt(var) if var > 0 else 0.0
        out["exact"] = False
        out["p_two_sided"] = min(1.0, math.erfc(abs(z) / math.sqrt(2.0)))
        # one-sided: continuity correction toward the null in the tested direction
        zg = (dev - 0.5) / math.sqrt(var) if var > 0 else 0.0
        zl = (dev + 0.5) / math.sqrt(var) if var > 0 else 0.0
        out["p_greater"] = min(1.0, 0.5 * math.erfc(zg / math.sqrt(2.0)))
        out["p_less"] = min(1.0, 0.5 * math.erfc(-zl / math.sqrt(2.0)))
        out["min_attainable_p"] = 0.0
    return out


def rank_biserial(result_or_diffs):
    """(W+ - W-) / (W+ + W-); 0 when no non-zero difference. Accepts a wilcoxon result or a list of differences."""
    if isinstance(result_or_diffs, dict):
        wp, wm = result_or_diffs["w_plus"], result_or_diffs["w_minus"]
    else:
        r = _rank(result_or_diffs)
        wp, wm = r["w_plus"], r["w_minus"]
    t = wp + wm
    return (wp - wm) / t if t > 0 else 0.0


def bootstrap_rank_biserial(diffs, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Percentile bootstrap of the matched-pairs rank-biserial r over resampled pairs (paired_stats.h
    bootstrapRankBiserial): RandomStream(seed).range(0, n - 1) draws, quantile7 percentiles; resamples without a
    non-zero difference give r = 0 and are counted as degenerate."""
    d = [float(x) for x in diffs if math.isfinite(x)]
    est = rank_biserial(d)
    out = {"estimate": est, "low": est, "high": est, "level": level, "resamples": 0, "degenerate": 0, "seed": seed}
    if not d or resamples < 1:
        return out
    rng = RandomStream(seed)
    last = len(d) - 1
    rs = []
    for _ in range(resamples):
        sample = [d[rng.range(0, last)] for _ in range(len(d))]
        if not any(x != 0.0 for x in sample):
            out["degenerate"] += 1
        rs.append(rank_biserial(sample))
    tail = (1.0 - level) / 2.0
    out["resamples"] = resamples
    out["low"] = quantile7(rs, tail)
    out["high"] = quantile7(rs, 1.0 - tail)
    return out


# ---------------------------------------------------------------------------------------------------------------------
# Holm (for R6-090; the runner never calls it)

def holm(cells, alpha=0.05):
    """Holm step-down over a fixed family. cells: list of (id, p or None); None = not run, counts as p = 1.
    Results in input order: dicts {id, p, run, adjusted_p, rejected}; ties in p ordered by input position."""
    out = []
    for cid, p in cells:
        run = p is not None
        out.append({"id": cid, "p": min(1.0, max(0.0, float(p))) if run else 1.0, "run": run, "adjusted_p": 1.0,
                    "rejected": False})
    m = len(out)
    order = sorted(range(m), key=lambda i: out[i]["p"])
    running = 0.0
    stopped = False
    for step, i in enumerate(order):
        k = float(m - step)
        running = max(running, min(1.0, k * out[i]["p"]))
        out[i]["adjusted_p"] = running
        if not stopped and out[i]["run"] and out[i]["p"] <= alpha / k:
            out[i]["rejected"] = True
        else:
            stopped = True
    return out


# ---------------------------------------------------------------------------------------------------------------------
# Bootstrap of an arbitrary statistic over independent units

def bootstrap_ci(values, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Percentile bootstrap over units (each value one independent unit or cluster summary): RandomStream draws,
    quantile7 percentiles. Returns (low, high); (nan, nan) for no units."""
    v = list(values)
    n = len(v)
    if n == 0:
        return (float("nan"), float("nan"))
    rng = RandomStream(seed)
    stats = [stat([v[rng.range(0, n - 1)] for _ in range(n)]) for _ in range(resamples)]
    tail = (1.0 - level) / 2.0
    return (quantile7(stats, tail), quantile7(stats, 1.0 - tail))


# ---------------------------------------------------------------------------------------------------------------------
# Correlations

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
    """Spearman rho (Pearson correlation of mid-ranks); nan when either side is constant."""
    if len(x) != len(y) or len(set(x)) < 2 or len(set(y)) < 2:
        return float("nan")
    rx, ry = _ranks(x), _ranks(y)
    mx, my = sum(rx) / len(rx), sum(ry) / len(ry)
    num = sum((a - mx) * (b - my) for a, b in zip(rx, ry))
    den = math.sqrt(sum((a - mx) ** 2 for a in rx) * sum((b - my) ** 2 for b in ry))
    return num / den


def spearman_bootstrap_ci(x, y, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Spearman rho with a percentile bootstrap over resampled (x, y) pairs; resamples with a constant side
    (rho undefined) are dropped and counted. Returns {estimate, low, high, resamples, undefined}."""
    n = len(x)
    est = spearman(x, y)
    out = {"estimate": est, "low": float("nan"), "high": float("nan"), "resamples": resamples, "undefined": 0}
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
    tail = (1.0 - level) / 2.0
    if rs:
        out["low"] = quantile7(rs, tail)
        out["high"] = quantile7(rs, 1.0 - tail)
    return out


def kendall_tau_b(x, y):
    n = len(x)
    conc = disc = tx = ty = 0
    for i in range(n):
        for j in range(i + 1, n):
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
