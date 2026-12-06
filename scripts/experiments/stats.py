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


# ---------------------------------------------------------------------------------------------------------- call log
# MG-706: the runner copies CALLS into attempts.jsonl (`stats` lines) so the deviation report can compare the methods
# an analysis called with the entry's methods and fallback. Only the outermost call of a logged method is recorded
# (bootstrap_ci inside spearman_bootstrap_ci is not); descriptive helpers (mean, median, quantile7, rank_biserial)
# are not methods and are not logged. Results are unchanged.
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


for _name, _method in LOGGED_METHODS.items():
    globals()[_name] = _logged(globals()[_name], _method)
