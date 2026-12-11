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
    # MG-1048 PD-01/PD-01b: the limits at k = 0 and k = n are exactly 0 and 1 (no 1-ULP residue of c -/+ h)
    return (0.0 if k == 0 else max(0.0, c - h), 1.0 if k == n else min(1.0, c + h))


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


def _signed_ranks(diffs, zero_method="wilcox"):
    """Mid-ranks of the non-zero finite differences (doubled, so they stay integers) and the rank sums. With
    zero_method "pratt" (Pratt 1959) the zeros are ranked with the rest and their ranks then dropped."""
    if zero_method not in ("wilcox", "pratt"):
        raise ValueError(f"zero_method {zero_method!r}")
    finite = [d for d in diffs if isinstance(d, (int, float)) and math.isfinite(d)]
    if zero_method == "pratt":
        return _pratt_ranks([float(d) for d in finite])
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


def _pratt_ranks(finite):
    """Pratt (1959): mid-ranks of |d| over every difference, zeros included; the zeros' ranks are then dropped."""
    n_all = len(finite)
    order = sorted(range(n_all), key=lambda i: abs(finite[i]))
    full = [0] * n_all
    i = 0
    while i < n_all:
        j = i
        while j + 1 < n_all and abs(finite[order[j + 1]]) == abs(finite[order[i]]):
            j += 1
        for k in range(i, j + 1):
            full[order[k]] = (i + 1) + (j + 1)
        i = j + 1
    doubled = [full[k] for k in range(n_all) if finite[k] != 0]
    signs = [finite[k] > 0 for k in range(n_all) if finite[k] != 0]
    w_plus = sum(d for d, pos in zip(doubled, signs) if pos) / 2.0
    w_minus = sum(d for d, pos in zip(doubled, signs) if not pos) / 2.0
    ties = len(set(doubled)) < len(doubled)
    return {"doubled": doubled, "w_plus": w_plus, "w_minus": w_minus, "pairs": n_all,
            "zeros": n_all - len(doubled), "tie_correction": None, "ties": ties, "pratt": True}


def wilcoxon_signed_rank(diffs, zero_method="wilcox"):
    """Wilcoxon signed-rank test on paired differences: zeros dropped (zero_method "pratt": ranked, then dropped),
    mid-ranks for ties, exact null distribution up to EXACT_LIMIT non-zero pairs, tie- and continuity-corrected normal
    approximation above. p_greater tests that the differences tend to be positive."""
    r = _signed_ranks(diffs, zero_method)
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
    if r.get("pratt"):  # ranks need not be 1..n: moments of the signed sum of the given ranks
        mu = sum(r["doubled"]) / 4.0
        var = sum(d * d for d in r["doubled"]) / 16.0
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
        sample = _draw(rng, d)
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



def bh(cells, q=0.05):
    """Benjamini-Hochberg step-up over one exploratory family (MG-709). cells: (id, p or None); None means not run
    and counts as p = 1. Returns {id, p, run, adjusted_p, rejected} in input order."""
    out = [{"id": cid, "p": min(1.0, max(0.0, float(p))) if p is not None else 1.0, "run": p is not None,
            "adjusted_p": 1.0, "rejected": False} for cid, p in cells]
    m = len(out)
    order = sorted(range(m), key=lambda i: out[i]["p"])
    running, cut = 1.0, 0
    for rank in range(m, 0, -1):  # adjusted p = min over j >= rank of m * p(j) / j
        i = order[rank - 1]
        running = min(running, m * out[i]["p"] / rank)
        out[i]["adjusted_p"] = running
        if not cut and out[i]["p"] <= rank * q / m:
            cut = rank
    for rank in range(1, cut + 1):
        out[order[rank - 1]]["rejected"] = out[order[rank - 1]]["run"]
    return out


def adjust_families(reg, raw):
    """Adjust every family of a multiplicity registry once (MG-709, called by R6-090 only). raw: {key: p or None};
    a confirmatory member missing from raw did not run and enters Holm as p = 1 (listed). Exploratory families take
    the reported keys under their prefix and use BH. Returns {family: {kind, correction, rows}}."""
    out = {}
    for fid, fam in sorted(reg["families"].items()):
        if fam["kind"] == "confirmatory":
            rows = holm([(k, raw.get(k)) for k in fam["members"]], fam.get("alpha", 0.05))
        else:
            keys = sorted(k for k in raw if k.startswith(fam["member_prefix"]))
            rows = bh([(k, raw[k]) for k in keys], fam.get("q", 0.05))
        out[fid] = {"kind": fam["kind"], "correction": fam["correction"], "rows": rows}
    return out

def bootstrap_ci(values, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Percentile bootstrap interval of stat over independent units; (nan, nan) without units."""
    v = list(values)
    n = len(v)
    if n == 0:
        return (float("nan"), float("nan"))
    rng = RandomStream(seed)
    stats = [stat(_draw(rng, v)) for _ in range(resamples)]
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
        idx = _draw(rng, list(range(n)))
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
# Effect sizes (MG-710, R6-124). Every effect is returned as a row that states the estimate, a two-sided interval, the
# method, n units, n clusters and the zero differences. Intervals are percentile bootstraps (quantile7) built on the
# one resampling routine `_draw`; a declared cluster (brief, song, workspace, album) is resampled first and its units
# next. BCa and the Newcombe intervals are not validated method ids: BCa is a sensitivity figure only.
# ---------------------------------------------------------------------------------------------------------------------
NAN = float("nan")


def _draw(rng, items):
    """n draws with replacement: the package's one resampling routine. A one-item list takes no random number."""
    n = len(items)
    if n == 1:
        return [items[0]]
    return [items[rng.range(0, n - 1)] for _ in range(n)]


def effect_row(effect, estimate, interval, method, n_units, n_clusters=None, zeros=0, level=0.95, **extra):
    row = {"effect": effect, "estimate": estimate, "interval": [interval[0], interval[1]], "level": level,
           "method": method, "n_units": n_units, "n_clusters": n_units if n_clusters is None else n_clusters,
           "zeros": zeros}
    row.update(extra)
    return row


def _undefined(v):
    return v is None or (isinstance(v, float) and math.isnan(v))


def _resample(rng, units=None, clusters=None):
    if clusters is None:
        return _draw(rng, units)
    return [u for c in _draw(rng, clusters) for u in _draw(rng, c)]


def _boot_values(stat, resamples, seed, units=None, clusters=None):
    """(statistics of the resamples that are defined, count of undefined ones)."""
    rng, vals, undefined = RandomStream(seed), [], 0
    if clusters is not None:
        CLUSTER_BOOTSTRAPS.append(len(clusters))  # MG-721: every two-stage resample is gated by the runner
    for _ in range(resamples):
        v = stat(_resample(rng, units, clusters))
        if _undefined(v):
            undefined += 1
        else:
            vals.append(v)
    return vals, undefined


def _limits(vals, level):
    tail = (1.0 - level) / 2.0
    return (quantile7(vals, tail), quantile7(vals, 1.0 - tail)) if vals else (NAN, NAN)


def percentile_bootstrap_ci(units, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95,
                            effect="statistic", zeros=0):
    """Percentile bootstrap over independent units (validated method id `percentile_bootstrap_ci`)."""
    u = list(units)
    if not u:
        return effect_row(effect, NAN, (NAN, NAN), "percentile_bootstrap_ci", 0, 0, zeros, level, reason="no units")
    vals, undefined = _boot_values(stat, resamples, seed, units=u)
    return effect_row(effect, stat(u), _limits(vals, level), "percentile_bootstrap_ci", len(u), len(u), zeros, level,
                      resamples=resamples, seed=seed, undefined=undefined)


def cluster_bootstrap_ci(clusters, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95,
                         effect="statistic", zeros=0):
    """Two-stage percentile bootstrap: clusters with replacement, then units inside each drawn cluster; the
    statistic sees the drawn units (validated method id `cluster_bootstrap_ci`)."""
    cl = [list(c) for c in clusters if len(c)]
    units = [x for c in cl for x in c]
    if not units:
        return effect_row(effect, NAN, (NAN, NAN), "cluster_bootstrap_ci", 0, 0, zeros, level, reason="no units")
    vals, undefined = _boot_values(stat, resamples, seed, clusters=cl)
    return effect_row(effect, stat(units), _limits(vals, level), "cluster_bootstrap_ci", len(units), len(cl), zeros,
                      level, resamples=resamples, seed=seed, undefined=undefined)


def bca_ci(units, stat=mean, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95, clusters=None,
           effect="statistic"):
    """Bias-corrected and accelerated interval (Efron 1987), jackknife acceleration over units (over clusters when
    clustered). Sensitivity only: never an entry's result method."""
    method = "bca_ci (sensitivity only)"
    cl = [list(c) for c in clusters if len(c)] if clusters is not None else None
    u = [x for c in cl for x in c] if cl is not None else list(units)
    groups = cl if cl is not None else [[x] for x in u]
    if len(groups) < 2:
        return effect_row(effect, stat(u) if u else NAN, (NAN, NAN), method, len(u), len(groups), 0, level,
                          reason="fewer than 2 units or clusters")
    est = stat(u)
    vals, undefined = _boot_values(stat, resamples, seed, units=u if cl is None else None, clusters=cl)
    share = sum(v < est for v in vals) / len(vals) if vals else 0.0
    jack = [stat([x for j, g in enumerate(groups) if j != i for x in g]) for i in range(len(groups))]
    jm = mean(jack)
    num, den = sum((jm - t) ** 3 for t in jack), sum((jm - t) ** 2 for t in jack)
    a = num / (6.0 * den ** 1.5) if den > 0 else 0.0
    if not vals or share <= 0.0 or share >= 1.0:
        return effect_row(effect, est, (NAN, NAN), method, len(u), len(groups), 0, level, resamples=resamples,
                          seed=seed, undefined=undefined, bias=NAN, acceleration=a,
                          reason="bias correction undefined (every resample on one side of the estimate)")
    z0 = _phi_inv(share)

    def adjusted(q):
        z = _phi_inv(q)
        return _phi(z0 + (z0 + z) / (1.0 - a * (z0 + z)))

    tail = (1.0 - level) / 2.0
    lo, hi = quantile7(vals, adjusted(tail)), quantile7(vals, adjusted(1.0 - tail))
    return effect_row(effect, est, (lo, hi), method, len(u), len(groups), 0, level, resamples=resamples, seed=seed,
                      undefined=undefined, bias=z0, acceleration=a)


def _finite(v):
    return [float(x) for x in v if isinstance(x, (int, float)) and math.isfinite(x)]


def _walsh_median(d):
    return median([(d[i] + d[j]) / 2.0 for i in range(len(d)) for j in range(i, len(d))]) if d else NAN


def hodges_lehmann(diffs, clusters=None, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Paired Hodges-Lehmann shift: median of the Walsh averages of all finite differences (zeros kept, counted)."""
    if clusters is not None:
        cl = [_finite(c) for c in clusters]
        d = [x for c in cl for x in c]
        row = cluster_bootstrap_ci(cl, _walsh_median, resamples, seed, level, "hodges_lehmann_shift")
    else:
        d = _finite(diffs)
        row = percentile_bootstrap_ci(d, _walsh_median, resamples, seed, level, "hodges_lehmann_shift")
    row["zeros"] = sum(1 for x in d if x == 0.0)
    return row


def hodges_lehmann_two_sample(x, y, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Two-sample Hodges-Lehmann shift: median of all differences x_i - y_j; each sample resampled on its own."""
    a, b = _finite(x), _finite(y)
    method = "percentile_bootstrap_ci (each sample resampled)"
    if not a or not b:
        return effect_row("hodges_lehmann_shift_two_sample", NAN, (NAN, NAN), method, len(a) + len(b),
                          level=level, reason="a sample is empty")

    def shift(p, q):
        return median([u - v for u in p for v in q])

    rng = RandomStream(seed)
    vals = [shift(_draw(rng, a), _draw(rng, b)) for _ in range(resamples)]
    return effect_row("hodges_lehmann_shift_two_sample", shift(a, b), _limits(vals, level), method, len(a) + len(b),
                      level=level, resamples=resamples, seed=seed, n_x=len(a), n_y=len(b))


def rank_biserial_row(diffs, clusters=None, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Matched-pairs rank-biserial r (zero differences dropped, as the test) with the zero count beside it."""
    if clusters is not None:
        cl = [_finite(c) for c in clusters]
        row = cluster_bootstrap_ci(cl, rank_biserial, resamples, seed, level, "rank_biserial")
        d = [x for c in cl for x in c]
    else:
        d = _finite(diffs)
        b = bootstrap_rank_biserial(d, resamples, seed, level)
        row = effect_row("rank_biserial", b["estimate"], (b["low"], b["high"]), "percentile_bootstrap_ci", len(d),
                         level=level, resamples=b["resamples"], seed=seed, degenerate=b["degenerate"])
    row["zeros"] = sum(1 for x in d if x == 0.0)
    return row


def _z(level):
    return _phi_inv(1.0 - (1.0 - level) / 2.0)


def risk_difference(k1, n1, k2, n2, level=0.95):
    """p1 - p2 of two independent proportions with Newcombe's hybrid score interval (1998, method 10)."""
    method = "newcombe_hybrid_score"
    if n1 <= 0 or n2 <= 0:
        return effect_row("risk_difference", NAN, (NAN, NAN), method, n1 + n2, level=level, reason="an arm is empty")
    z = _z(level)
    p1, p2 = k1 / n1, k2 / n2
    l1, u1 = wilson(k1, n1, z)
    l2, u2 = wilson(k2, n2, z)
    d = p1 - p2
    lo = d - math.sqrt((p1 - l1) ** 2 + (u2 - p2) ** 2)
    hi = d + math.sqrt((u1 - p1) ** 2 + (p2 - l2) ** 2)
    return effect_row("risk_difference", d, (lo, hi), method, n1 + n2, level=level, n_1=n1, n_2=n2)


def paired_risk_difference(a, b, c, d, level=0.95):
    """Paired p1 - p2 = (b - c) / n from the 2 x 2 table (a both, b arm 1 only, c arm 2 only, d neither) with
    Newcombe's paired score interval (1998, Stat Med 17:2635-2650, method 8: plain phi, 0 when its denominator is 0).
    Method id newcombe_paired_score (kept for frozen parity, rulings 36); method 10 is paired_risk_difference_m10."""
    return _newcombe_paired(a, b, c, d, level, False)


def paired_risk_difference_m10(a, b, c, d, level=0.95):
    """As paired_risk_difference with Newcombe's method 10 (1998, p. 2639): the phi numerator ad - bc becomes
    max(ad - bc - n/2, 0) when ad > bc (unchanged otherwise). Method id newcombe_paired_score_m10."""
    return _newcombe_paired(a, b, c, d, level, True)


def _newcombe_paired(a, b, c, d, level, corrected):
    method = "newcombe_paired_score_m10" if corrected else "newcombe_paired_score"
    n = a + b + c + d
    if n <= 0:
        return effect_row("paired_risk_difference", NAN, (NAN, NAN), method, 0, level=level, reason="no pairs")
    z = _z(level)
    p1, p2 = (a + b) / n, (a + c) / n
    l1, u1 = wilson(a + b, n, z)
    l2, u2 = wilson(a + c, n, z)
    den = float(a + b) * (c + d) * (a + c) * (b + d)
    num = a * d - b * c
    if corrected and num > 0:
        num = max(num - n / 2, 0.0)
    phi = num / math.sqrt(den) if den > 0 else 0.0
    diff = p1 - p2
    dl1, du1, dl2, du2 = p1 - l1, u1 - p1, p2 - l2, u2 - p2
    lo = diff - math.sqrt(max(0.0, dl1 ** 2 - 2 * phi * dl1 * du2 + du2 ** 2))
    hi = diff + math.sqrt(max(0.0, du1 ** 2 - 2 * phi * du1 * dl2 + dl2 ** 2))
    return effect_row("paired_risk_difference", diff, (max(-1.0, lo), min(1.0, hi)), method, n, level=level, phi=phi,
                      discordant=b + c)


def _binom_cdf(k, n, p):
    """P(X <= k) for X ~ Binomial(n, p), summed in log space."""
    if k < 0:
        return 0.0
    if k >= n or p <= 0.0:
        return 1.0
    if p >= 1.0:
        return 0.0
    lp, lq = math.log(p), math.log1p(-p)
    return min(1.0, sum(math.exp(math.lgamma(n + 1) - math.lgamma(i + 1) - math.lgamma(n - i + 1) + i * lp
                                 + (n - i) * lq) for i in range(k + 1)))


def clopper_pearson(k, n, level=0.95):
    """Exact two-sided interval of k / n with equal tails (alpha / 2 each), by bisection on the binomial tails:
    the lower limit solves P(X >= k | p) = alpha / 2, the upper P(X <= k | p) = alpha / 2."""
    if n <= 0:
        return (NAN, NAN)
    tail = (1.0 - level) / 2.0

    def solve(f, rising):  # p with f(p) = tail; f rises (or falls) with p
        lo, hi = 0.0, 1.0
        for _ in range(200):
            mid = (lo + hi) / 2
            if (f(mid) < tail) == rising:
                lo = mid
            else:
                hi = mid
        return (lo + hi) / 2

    low = 0.0 if k <= 0 else solve(lambda p: 1.0 - _binom_cdf(k - 1, n, p), True)
    high = 1.0 if k >= n else solve(lambda p: _binom_cdf(k, n, p), False)
    return (low, high)


def mcnemar_odds_ratio(b, c, level=0.95):
    """Conditional odds ratio b / c of McNemar's discordant pairs with the exact (Clopper-Pearson) interval of
    b / (b + c) mapped by p / (1 - p); conditional on b + c."""
    method = "clopper_pearson_exact (conditional on b + c)"
    n = b + c
    if n <= 0:
        return effect_row("mcnemar_odds_ratio", NAN, (NAN, NAN), method, 0, level=level,
                          reason="no discordant pairs (b = c = 0)")
    lo, hi = clopper_pearson(b, n, level)
    est = b / c if c > 0 else math.inf
    return effect_row("mcnemar_odds_ratio", est, (lo / (1.0 - lo), hi / (1.0 - hi) if hi < 1.0 else math.inf), method,
                      n, level=level, b=b, c=c)


def _pairs_stat(f):
    return lambda s: f([p[0] for p in s], [p[1] for p in s])


def _correlation_row(name, f, x, y, clusters, resamples, seed, level):
    stat = _pairs_stat(f)
    if clusters is not None:
        return cluster_bootstrap_ci([list(c) for c in clusters], stat, resamples, seed, level, name)
    return percentile_bootstrap_ci(list(zip(x, y)), stat, resamples, seed, level, name)


def spearman_row(x=(), y=(), clusters=None, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Spearman rho over (x, y) pairs (clusters: lists of pairs); resamples with a constant side are counted."""
    return _correlation_row("spearman_rho", spearman, x, y, clusters, resamples, seed, level)


def kendall_row(x=(), y=(), clusters=None, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Kendall tau-b over (x, y) pairs (clusters: lists of pairs); resamples with a constant side are counted."""
    return _correlation_row("kendall_tau_b", kendall_tau_b, x, y, clusters, resamples, seed, level)


def _icc1_parts(groups):
    k, n = len(groups), sum(len(g) for g in groups)
    if k < 2 or n <= k:
        return None
    grand = sum(x for g in groups for x in g) / n
    means = [sum(g) / len(g) for g in groups]
    msb = sum(len(g) * (m - grand) ** 2 for g, m in zip(groups, means)) / (k - 1)
    msw = sum((x - m) ** 2 for g, m in zip(groups, means) for x in g) / (n - k)
    n0 = (n - sum(len(g) ** 2 for g in groups) / n) / (k - 1)
    den = msb + (n0 - 1.0) * msw
    return {"icc": (msb - msw) / den if den > 0 else NAN, "between": (msb - msw) / n0, "within": msw, "n0": n0}


def icc1(groups, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """ICC(1) of units (seeds) nested in clusters (briefs) by one-way random-effects ANOVA (n0 for unbalanced
    groups); negative estimates are reported as computed. Interval: percentile bootstrap over whole clusters."""
    gs = [_finite(g) for g in groups]
    gs = [g for g in gs if g]
    n = sum(len(g) for g in gs)
    method = "cluster_bootstrap_ci (clusters resampled whole)"
    parts = _icc1_parts(gs)
    if parts is None:
        return effect_row("icc1", NAN, (NAN, NAN), method, n, len(gs), level=level,
                          reason="fewer than 2 clusters or no replicate within a cluster")

    def stat(sample):
        p = _icc1_parts(sample)
        return p["icc"] if p else NAN

    rng, vals, undefined = RandomStream(seed), [], 0
    for _ in range(resamples):
        v = stat(_draw(rng, gs))
        if _undefined(v):
            undefined += 1
        else:
            vals.append(v)
    return effect_row("icc1", parts["icc"], _limits(vals, level), method, n, len(gs), level=level,
                      components={"between": parts["between"], "within": parts["within"]}, n0=parts["n0"],
                      resamples=resamples, seed=seed, undefined=undefined)


# ---------------------------------------------------------------------------------------------------------------------
# Equivalence (MG-708, R6-122). Two one-sided tests against the margin m (the smallest effect size of interest) that
# the frozen entry declares in its null branch, in the unit of the primary estimate. Equivalence needs the 90%
# interval inside (-m, m) (and, for paired location, the TOST p below 0.05 as well); the difference test is the
# two-sided Wilcoxon p for paired location and "the 95% interval excludes 0" otherwise. Every result carries one of
# four outcomes (equivalence_outcome).
# ---------------------------------------------------------------------------------------------------------------------
ALPHA_TOST = 0.05


def equivalence_outcome(different, equivalent, margin):
    """The four labels: difference / equivalent within +/-m / difference but within margin / inconclusive."""
    if different and equivalent:
        return "difference but within margin"
    if equivalent:
        return f"equivalent within +/-{margin:g}"
    return "difference" if different else "inconclusive"


def _check_margin(margin):
    if not (isinstance(margin, (int, float)) and math.isfinite(margin) and margin > 0):
        raise ValueError(f"margin must be a positive number, got {margin!r}")


def _tost_row(kind, margin, estimate, iv90, iv95, method, n, different, equivalent, **extra):
    return dict(kind=kind, margin=margin, estimate=estimate, interval90=list(iv90), interval95=list(iv95),
                p_lower=extra.pop("p_lower", None), p_upper=extra.pop("p_upper", None),
                p_tost=extra.pop("p_tost", None), p_difference=extra.pop("p_difference", None),
                equivalent=bool(equivalent), different=bool(different),
                outcome=equivalence_outcome(different, equivalent, margin), method=method, n=n, **extra)


def _inside(iv, margin):
    return all(math.isfinite(v) for v in iv) and -margin < iv[0] and iv[1] < margin


def hl_exact_interval(diffs, level=0.90):
    """Exact Hodges-Lehmann interval of paired differences: the C-th smallest and C-th largest Walsh averages, where
    C = 1 + max{k : P(T+ <= k) <= (1 - level) / 2} under the no-ties signed-rank null on all n finite differences
    (Hollander and Wolfe). Infinite limits when n is too small for any such k."""
    d = _finite(diffs)
    n = len(d)
    walsh = sorted((d[i] + d[j]) / 2.0 for i in range(n) for j in range(i, n))
    m = len(walsh)
    dist = [1.0] + [0.0] * m  # P(T+ = t) for ranks 1..n
    for r in range(1, n + 1):
        dist = [dist[t] * 0.5 + (dist[t - r] * 0.5 if t >= r else 0.0) for t in range(m + 1)]
    half, cum, c = (1.0 - level) / 2.0, 0.0, 0
    for k in range(m + 1):
        cum += dist[k]
        if cum > half + 1e-12:
            break
        c = k + 1
    if c == 0:
        return (-math.inf, math.inf), 0
    return (walsh[c - 1], walsh[m - c]), c


def tost_paired(diffs, margin):
    """Paired-location TOST: one-sided Wilcoxon tests of d + m > 0 and d - m < 0, TOST p = the larger, with the
    exact Hodges-Lehmann 90% (and 95%) interval. Equivalent when the TOST p < 0.05 and the 90% interval lies inside
    (-m, m); different when the two-sided Wilcoxon p on d < 0.05."""
    _check_margin(margin)
    d = _finite(diffs)
    lo = wilcoxon_signed_rank([x + margin for x in d])
    hi = wilcoxon_signed_rank([x - margin for x in d])
    p_lower, p_upper = lo["p_greater"], hi["p_less"]
    p_tost = max(p_lower, p_upper)
    p_diff = wilcoxon_signed_rank(d)["p_two_sided"]
    iv90, c90 = hl_exact_interval(d, 0.90)
    iv95, _ = hl_exact_interval(d, 0.95)
    est = _walsh_median(d) if d else NAN
    return _tost_row("paired_location", margin, est, iv90, iv95, "wilcoxon_tost_hl_exact", len(d),
                     p_diff < ALPHA_TOST, p_tost < ALPHA_TOST and _inside(iv90, margin), p_lower=p_lower,
                     p_upper=p_upper, p_tost=p_tost, p_difference=p_diff, hl_order=c90)


def _interval_tost(kind, row90, row95, margin, n, method):
    iv90, iv95 = tuple(row90["interval"]), tuple(row95["interval"])
    if _undefined(row90["estimate"]):
        return _tost_row(kind, margin, NAN, iv90, iv95, method, n, False, False, reason=row90.get("reason"))
    different = all(math.isfinite(v) for v in iv95) and (iv95[0] > 0 or iv95[1] < 0)
    return _tost_row(kind, margin, row90["estimate"], iv90, iv95, method, n, different, _inside(iv90, margin))


def tost_proportions(k1, n1, k2, n2, margin):
    """Independent proportions: equivalence when Newcombe's hybrid score 90% interval of p1 - p2 lies in (-m, m)."""
    _check_margin(margin)
    return _interval_tost("independent_proportions", risk_difference(k1, n1, k2, n2, 0.90),
                          risk_difference(k1, n1, k2, n2, 0.95), margin, n1 + n2, "newcombe_hybrid_score_tost")


def tost_paired_proportions(a, b, c, d, margin, newcombe_method=8):
    """Paired proportions (2 x 2 table a, b, c, d): equivalence when Newcombe's paired score 90% interval lies in
    (-m, m). newcombe_method 8 (default, plain phi, method newcombe_paired_score_tost) or 10 (corrected phi,
    newcombe_paired_score_m10_tost)."""
    _check_margin(margin)
    if type(newcombe_method) is not int or newcombe_method not in (8, 10):
        raise ValueError(f"newcombe_method must be 8 or 10, got {newcombe_method!r}")
    f = paired_risk_difference_m10 if newcombe_method == 10 else paired_risk_difference
    return _interval_tost("paired_proportions", f(a, b, c, d, 0.90), f(a, b, c, d, 0.95), margin, a + b + c + d,
                          "newcombe_paired_score_m10_tost" if newcombe_method == 10 else "newcombe_paired_score_tost")


def tost_correlation(r, n, margin, kind="spearman"):
    """Correlation TOST by Fisher z: one-sided z tests of rho > -m and rho < m, 90% and 95% intervals by tanh.
    Standard error 1/sqrt(n - 3) (Pearson) or sqrt((1 + r^2 / 2) / (n - 3)) (Spearman; Bonett and Wright 2000).
    The margin must lie in (0, 1)."""
    _check_margin(margin)
    if margin >= 1:
        raise ValueError(f"a correlation margin must be below 1, got {margin!r}")
    method = f"fisher_z_tost ({kind})"
    if not (isinstance(r, (int, float)) and math.isfinite(r)) or abs(r) >= 1 or n <= 3:
        return _tost_row("correlation", margin, NAN, (NAN, NAN), (NAN, NAN), method, n, False, False,
                         reason="n <= 3 or |r| = 1: Fisher z not estimable")
    se = math.sqrt((1 + r * r / 2) / (n - 3)) if kind == "spearman" else 1 / math.sqrt(n - 3)
    z = math.atanh(r)
    p_lower = 1 - _phi((z - math.atanh(-margin)) / se)
    p_upper = _phi((z - math.atanh(margin)) / se)
    p_diff = 2 * (1 - _phi(abs(z) / se))
    iv90 = (math.tanh(z - _z(0.90) * se), math.tanh(z + _z(0.90) * se))
    iv95 = (math.tanh(z - _z(0.95) * se), math.tanh(z + _z(0.95) * se))
    p_tost = max(p_lower, p_upper)
    return _tost_row("correlation", margin, r, iv90, iv95, method, n, p_diff < ALPHA_TOST, p_tost < ALPHA_TOST,
                     p_lower=p_lower, p_upper=p_upper, p_tost=p_tost, p_difference=p_diff, se=se)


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


def power_binomial_less(n, p1, p0, alpha=0.05):
    """Exact power of the one-sided binomial test of H0 p >= p0 at level alpha when the true rate is p1 (< p0)."""
    kc = -1
    while kc + 1 <= n and _binom_cdf(kc + 1, n, p0) <= alpha:
        kc += 1
    return 0.0 if kc < 0 else _binom_cdf(kc, n, p1)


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



def binomial_mde(n, p0, alpha=0.05, power=POWER_TARGET):
    """p0 - p1, p1 the largest true rate the one-sided exact binomial test (H0 p >= p0) detects with the given power
    at this n (E05, E08); None when no n-sized test can reject."""
    if n <= 0 or power_binomial_less(n, 0.0, p0, alpha) < power:
        return None
    return round(mde(lambda e: power_binomial_less(n, p0 - e, p0, alpha), target=power, hi=p0, tol=1e-7), 6)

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
    argv = sys.argv[1:] if argv is None else list(argv)
    if argv[:1] == ["multiverse"]:
        return multiverse_main(argv[1:])  # MG-714
    if argv[:1] == ["validate"]:
        return validate_main(argv[1:])  # MG-721
    ap = argparse.ArgumentParser(prog="stats.py", description="Power and MDE of a Round 6 experiment entry "
                                 "(`stats.py multiverse ...`: specification curve, MG-714; `stats.py validate`: method validation, "
                                 "MG-721)")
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


# ---------------------------------------------------------------------------------------------------------------------
# Sign test, sign-flip permutation test and the multiverse / specification curve (MG-714, R6-125; Steegen et al. 2016,
# doi:10.1177/1745691616658637; Simonsohn, Simmons and Nelson 2020, doi:10.1038/s41562-020-0912-z). The curve is a
# descriptive sensitivity analysis: no joint test, no p-value for the multiverse, and the frozen primary stays the
# reported result (it is read, never written). Random draws use random.Random(seed), passed explicitly.
# ---------------------------------------------------------------------------------------------------------------------
MULTIVERSE_SEED = 20261203
MULTIVERSE_LIMIT = 512
MULTIVERSE_RESAMPLES = 1999
PERMUTATION_EXACT_MAX = 16      # exact enumeration up to 2^16 sign arrangements
PERMUTATION_FLIPS = 9999
# Allowed dimensions and options; the first option is the one an undeclared dimension takes. `reference` takes the
# keys of the raw rows' values.
MULTIVERSE_DIMENSIONS = {
    "aggregation": ("seed_mean", "seed_median", "first_seed"),
    "zeros": ("drop", "pratt"),
    "exclusions": ("as_registered", "failures_as_failures"),
    "unknown": ("exclude", "pessimistic", "incomparable"),
    "test": ("wilcoxon", "sign", "permutation"),
    "interval": ("percentile", "bca", "cluster_percentile"),
}
# MG-822 (E39 deviation D1): `first_seed` keeps each unit's value from its lowest seed among the rows the other choices
# keep (row order breaks a tie or a missing seed); `cluster_percentile` is the two-stage cluster bootstrap over the raw
# rows' `cluster` field (a row without one is its own unit's cluster); with a declared `min_clusters` and fewer clusters
# the interval is not estimable and the estimate, test and sign are unchanged (an interval never decides the sign).
MULTIVERSE_NOTE = ("descriptive sensitivity analysis; no joint test and no multiverse p-value; the frozen primary stays "
                   "the reported result")


def sign_test(diffs, zero_method="drop"):
    """Exact two-sided sign test (binomial, p = 1/2). zero_method "pratt" keeps the zeros in n and splits them evenly
    between the signs, an odd one to the smaller side (conservative)."""
    d = _finite(diffs)
    pos, neg = sum(1 for x in d if x > 0), sum(1 for x in d if x < 0)
    zeros = len(d) - pos - neg
    if zero_method == "pratt":
        pos, neg = pos + zeros // 2, neg + zeros // 2
        if zeros % 2:
            if pos < neg:
                pos += 1
            else:
                neg += 1
    elif zero_method != "drop":
        raise ValueError(f"zero_method {zero_method!r}")
    n = pos + neg
    out = {"n": n, "positive": pos, "negative": neg, "zeros": zeros, "p_two_sided": 1.0, "p_greater": 1.0,
           "p_less": 1.0}
    if n:
        le, ge = _binom_cdf(pos, n, 0.5), 1.0 - _binom_cdf(pos - 1, n, 0.5)
        out.update(p_two_sided=min(1.0, 2.0 * min(le, ge)), p_greater=min(1.0, ge), p_less=min(1.0, le))
    return out


def permutation_test(diffs, seed=MULTIVERSE_SEED, flips=PERMUTATION_FLIPS, rng=None):
    """Sign-flip permutation test of the mean of paired differences: exact over every sign arrangement of the
    non-zero differences up to 2^PERMUTATION_EXACT_MAX, otherwise `flips` seeded random arrangements
    (p = (1 + hits) / (flips + 1)). Two-sided: |mean| at least the observed one."""
    d = _finite(diffs)
    out = {"n": len(d), "mean": mean(d) if d else NAN, "p_two_sided": 1.0, "exact": True}
    nz = [abs(x) for x in d if x != 0]
    if not nz:
        return out
    target, tol = abs(sum(d)), 1e-9 * (1.0 + sum(nz))
    if len(nz) <= PERMUTATION_EXACT_MAX:
        hits, total = 0, 1 << len(nz)
        for mask in range(total):
            s = sum(-x if (mask >> i) & 1 else x for i, x in enumerate(nz))
            hits += abs(s) >= target - tol
        out["p_two_sided"] = hits / total
        return out
    rng = rng if rng is not None else random.Random(seed)
    hits = sum(abs(sum(x if rng.random() < 0.5 else -x for x in nz)) >= target - tol for _ in range(flips))
    out.update(p_two_sided=(1 + hits) / (flips + 1), exact=False, flips=flips, seed=seed)
    return out


def _sign(x):
    return (x > 0) - (x < 0)


def _clean(v):
    """JSON-safe number: nan and infinities become None."""
    return None if v is None or (isinstance(v, float) and not math.isfinite(v)) else v


def multiverse_dimensions(decl, rows):
    """{name: (options, preregistered)} for every dimension, declared or default, in a fixed order (declared first)."""
    refs = sorted({k for r in rows if isinstance(r.get("values"), dict) for k in r["values"]})
    dims = {}
    for d in decl.get("dimensions", []):
        dims[d["name"]] = (list(d["options"]), d["preregistered"])
    for name, options in MULTIVERSE_DIMENSIONS.items():
        dims.setdefault(name, ([options[0]], options[0]))
    if "reference" not in dims and len(refs) == 1:
        dims["reference"] = ([refs[0]], refs[0])
    return dims


def validate_multiverse(decl, rows):
    """Problems of a declaration and its raw rows (empty means valid)."""
    out = []
    if not isinstance(decl, dict) or decl.get("schema") != "mg.multiverse.declaration/1":
        return ["declaration schema is not mg.multiverse.declaration/1"]
    for key in ("entry", "primary"):
        if not isinstance(decl.get(key), str) or not re.fullmatch(r"[A-Za-z0-9_.-]+", decl.get(key) or ""):
            out.append(f"declaration {key} missing or not a plain name")
    if not isinstance(rows, list) or not rows:
        return out + ["raw table has no rows"]
    refs = set()
    for i, r in enumerate(rows):
        if r.get("status") not in ("ok", "technical_failure"):
            out.append(f"raw row {i}: status {r.get('status')!r} is not ok or technical_failure")
        vals = r.get("values")
        if not isinstance(vals, dict) or "unit" not in r:
            out.append(f"raw row {i}: unit or values missing")
            continue
        for k, v in vals.items():
            refs.add(k)
            if v is not None and not (isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)):
                out.append(f"raw row {i}: value {k} is neither a number nor null")
    seen = set()
    for d in decl.get("dimensions") or []:
        name = d.get("name") if isinstance(d, dict) else None
        allowed = sorted(refs) if name == "reference" else MULTIVERSE_DIMENSIONS.get(name)
        if allowed is None:
            out.append(f"unknown dimension {name!r}")
            continue
        if name in seen:
            out.append(f"dimension {name} declared twice")
        seen.add(name)
        opts = d.get("options")
        if not isinstance(opts, list) or not opts or len(set(opts)) != len(opts):
            out.append(f"dimension {name}: options missing or repeated")
            continue
        for o in opts:
            if o not in allowed:
                out.append(f"dimension {name}: unknown option {o!r}")
        if d.get("preregistered") not in opts:
            out.append(f"dimension {name}: the preregistered option must be exactly one of its options")
    if "reference" not in seen and len(refs) != 1:
        out.append("several references in the raw table: declare a reference dimension")
    for key in ("failure_value", "frozen_estimate"):
        if key in decl and not (isinstance(decl[key], (int, float)) and math.isfinite(decl[key])):
            out.append(f"{key} is not a finite number")
    if "resamples" in decl and not (isinstance(decl["resamples"], int) and decl["resamples"] >= 1):
        out.append("resamples is not a positive integer")
    if "min_clusters" in decl and not (isinstance(decl["min_clusters"], int) and decl["min_clusters"] >= 1):
        out.append("min_clusters is not a positive integer")
    return out


def enumerate_specifications(dims):
    """Full factorial in declaration order: list of {dimension: option}."""
    import itertools
    names = list(dims)
    return [dict(zip(names, combo)) for combo in itertools.product(*(dims[n][0] for n in names))]


def sample_specifications(specs, dims, limit=MULTIVERSE_LIMIT, seed=MULTIVERSE_SEED):
    """At most `limit` specifications. Above it, a stratified sample: strata are the options of the dimension with the
    most options (first declared on ties), `limit` shared as evenly as possible (remainder to the first strata), each
    stratum sampled without replacement with one random.Random(seed); the preregistered specification is always kept
    (it replaces the last sampled member of its stratum). Enumeration order is kept."""
    if len(specs) <= limit:
        return list(specs), False
    prereg = {n: dims[n][1] for n in dims}
    stratum_dim = max(dims, key=lambda n: (len(dims[n][0]), -list(dims).index(n)))
    options = dims[stratum_dim][0]
    base, rem = divmod(limit, len(options))
    rng, chosen = random.Random(seed), []
    for k, opt in enumerate(options):
        members = [i for i, s in enumerate(specs) if s[stratum_dim] == opt]
        take = rng.sample(members, min(len(members), base + (1 if k < rem else 0)))
        pre = [i for i in members if specs[i] == prereg]
        if pre and pre[0] not in take:
            take[-1] = pre[0]
        chosen += take
    return [specs[i] for i in sorted(chosen)], True


def failure_value(decl, rows, reference):
    """The declared failure value, else the smallest observed value of the reference (most unfavourable)."""
    if "failure_value" in decl:
        return float(decl["failure_value"])
    seen = [r["values"].get(reference) for r in rows if r.get("status") == "ok"]
    seen = [float(v) for v in seen if v is not None]
    return min(seen) if seen else 0.0


def analyse_specification(rows, options, decl, resamples=MULTIVERSE_RESAMPLES):
    """Re-run the analysis of one specification over the stored raw rows: reference, technical failures, unknown
    values, seed aggregation per unit, zeros, test and interval (plan A1-A3). Returns the specification row."""
    ref = options["reference"]
    fail = failure_value(decl, rows, ref)
    per_unit, cluster_of = {}, {}
    for i, r in enumerate(rows):
        if r["status"] == "technical_failure":
            if options["exclusions"] == "as_registered":
                continue
            v = fail
        else:
            v = r["values"].get(ref)
            if v is None:
                if options["unknown"] == "exclude":
                    continue
                v = fail if options["unknown"] == "pessimistic" else 0.0
        seed = r.get("seed")
        key = (0, seed, i) if isinstance(seed, (int, float)) and not isinstance(seed, bool) else (1, 0, i)
        per_unit.setdefault(str(r["unit"]), []).append((key, float(v)))
        cluster_of.setdefault(str(r["unit"]), str(r.get("cluster", r["unit"])))
    if options["aggregation"] == "first_seed":
        units = [(u, min(per_unit[u])[1]) for u in sorted(per_unit)]
    else:
        agg = mean if options["aggregation"] == "seed_mean" else median
        units = [(u, agg([v for _, v in per_unit[u]])) for u in sorted(per_unit)]
    if options["zeros"] == "drop":
        units = [(u, v) for u, v in units if v != 0.0]
    vals = [v for _, v in units]
    row = {"options": dict(options), "n_units": len(vals)}
    if not vals:
        row.update(effect=None, estimate=None, interval=[None, None], p_raw=None, significant=False,
                   reason="no usable unit")
        return row
    test = options["test"]
    if test == "wilcoxon":
        p = wilcoxon_signed_rank(vals, "pratt" if options["zeros"] == "pratt" else "wilcox")["p_two_sided"]
        stat, effect = _walsh_median, "hodges_lehmann_shift"
    elif test == "sign":
        p = sign_test(vals, options["zeros"])["p_two_sided"]
        stat, effect = median, "median_difference"
    else:
        p = permutation_test(vals, seed=MULTIVERSE_SEED)["p_two_sided"]
        stat, effect = mean, "mean_difference"
    if options["interval"] == "percentile":
        iv = percentile_bootstrap_ci(vals, stat, resamples, BOOTSTRAP_SEED, effect=effect)
    elif options["interval"] == "cluster_percentile":
        groups = {}
        for u, v in units:
            groups.setdefault(cluster_of[u], []).append(v)
        clusters = [groups[c] for c in sorted(groups)]
        if len(clusters) < decl.get("min_clusters", 0):
            iv = {"interval": [NAN, NAN]}
            row["interval_reason"] = f"{len(clusters)} clusters, fewer than the validated {decl['min_clusters']}"
        else:
            iv = cluster_bootstrap_ci(clusters, stat, resamples, BOOTSTRAP_SEED, effect=effect)
        row["n_clusters"] = len(clusters)
    else:
        iv = bca_ci(vals, stat, resamples, BOOTSTRAP_SEED, effect=effect)
    row.update(effect=effect, estimate=_clean(stat(vals)), interval=[_clean(x) for x in iv["interval"]],
               p_raw=_clean(p), significant=bool(p < 0.05))
    return row


def robustness_label(same_sign_share):
    return "robust" if same_sign_share >= 0.9 else ("fragile" if same_sign_share < 0.5 else "mixed")


# Raw tables of the confirmatory primaries for E39 (chore C13, amendment (h); mapping in
# docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md). A source runner writes results/E-NN/raw.json beside
# its result (an added output; the runner lists its sha256 in the manifest's raw_tables). Frozen levels shared by the
# Hodges-Lehmann sources: zeros kept in the estimate (pratt), the estimate's test (wilcoxon), percentile interval.
RAW_LEVELS_HL = {"aggregation": "seed_mean", "zeros": "pratt", "exclusions": "as_registered", "unknown": "exclude",
                 "test": "wilcoxon", "interval": "percentile"}


def raw_row(unit, reference, value=None, seed=None, ok=True, cluster=None):
    """One mg.multiverse.raw/1 row: a technical failure keeps its row (value null); an unknown value is null."""
    row = {"unit": str(unit), "status": "ok" if ok else "technical_failure",
           "values": {reference: _clean(float(value)) if ok and value is not None else None}}
    if seed is not None:
        row["seed"] = seed
    if cluster is not None:
        row["cluster"] = str(cluster)
    return row


def raw_arm_rows(unit, reference, seeds, a, b):
    """Rows of one unit whose source value is mean(arm a over its valued seeds) minus mean(arm b over its valued seeds).
    a, b: {seed: value} for the seeds where each arm ran (None = ran, value unknown). A seed where an arm did not run
    is a technical_failure row. When both arms are valued on the same seeds each row is that seed's difference;
    otherwise (one arm lost a seed the other kept) the rows of the seeds valued in both carry the unit's source value,
    so the seed mean under as_registered reproduces the source (with no common seed, the first valued seed carries it).
    A seed that ran in both arms without a value in both is null (unknown)."""
    va = {s: v for s, v in a.items() if v is not None}
    vb = {s: v for s, v in b.items() if v is not None}
    unit_value = mean(list(va.values())) - mean(list(vb.values())) if va and vb else None
    carry = sorted(set(va) & set(vb), key=seeds.index) or ([s for s in seeds if s in va or s in vb][:1]
                                                             if unit_value is not None else [])
    rows = []
    for s in seeds:
        if s in carry:
            value = va[s] - vb[s] if set(va) == set(vb) else unit_value
            rows.append(raw_row(unit, reference, value, s, True))
        else:
            rows.append(raw_row(unit, reference, None, s, s in a and s in b))
    return rows


def write_raw_table(out_dir, rows, reference, preregistered=None, skipped=()):
    """Write raw.json (mg.multiverse.raw/1) into the run folder and return its path."""
    import json
    doc = {"schema": "mg.multiverse.raw/1", "preregistered": dict(preregistered or RAW_LEVELS_HL),
           "skipped": list(skipped), "reference": reference, "rows": rows}
    path = out_dir / "raw.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes((json.dumps(doc, indent=1, sort_keys=True, allow_nan=False) + "\n").encode("utf-8"))
    return path


def specification_curve(decl, rows, frozen_estimate, frozen_source="declaration"):
    """The specification curve (mg.multiverse.curve/1) of one primary: every (or the sampled) specification and the
    summary shares, the most influential dimension and the robustness label against the frozen estimate."""
    import hashlib
    import json
    dims = multiverse_dimensions(decl, rows)
    full = enumerate_specifications(dims)
    specs, sampled = sample_specifications(full, dims)
    prereg = {n: dims[n][1] for n in dims}
    resamples = decl.get("resamples", MULTIVERSE_RESAMPLES)
    want = _sign(frozen_estimate)
    out_specs = []
    for k, opts in enumerate(specs, 1):
        row = analyse_specification(rows, opts, decl, resamples)
        row["agrees"] = row["estimate"] is not None and _sign(row["estimate"]) == want
        row = dict({"id": f"S{k:03d}", "preregistered": opts == prereg}, **row)
        out_specs.append(row)
    n = len(out_specs)
    effects = [s["estimate"] for s in out_specs if s["estimate"] is not None]
    same = sum(s["agrees"] for s in out_specs) / n
    moves, best = {}, None
    for name in dims:
        if len(dims[name][0]) < 2:
            continue
        meds = [median([s["estimate"] for s in out_specs if s["options"][name] == o and s["estimate"] is not None])
                for o in dims[name][0]]
        meds = [m for m in meds if not math.isnan(m)]
        moves[name] = (max(meds) - min(meds)) if len(meds) > 1 else 0.0
        if best is None or moves[name] > moves[best]:
            best = name
    canon = json.dumps(decl, sort_keys=True, separators=(",", ":")).encode("utf-8")
    return {
        "schema": "mg.multiverse.curve/1", "entry": decl["entry"], "primary": decl["primary"],
        "frozen_estimate": frozen_estimate, "frozen_source": frozen_source,
        "declaration_sha256": hashlib.sha256(canon).hexdigest(), "raw_sha256": decl.get("raw_sha256"),
        "dimensions": [{"name": k, "options": v[0], "preregistered": v[1]} for k, v in dims.items()],
        "n_full": len(full), "sampled": sampled, "seed": MULTIVERSE_SEED, "resamples": resamples,
        "specifications": out_specs,
        "summary": {"n": n, "same_sign_share": same,
                    "significant_share": sum(s["significant"] for s in out_specs) / n,
                    "not_estimable": sum(s["estimate"] is None for s in out_specs),
                    "median_effect": _clean(median(effects)) if effects else None,
                    "effect_range": [min(effects), max(effects)] if effects else [None, None],
                    "effect_range_by_dimension": moves, "most_influential_dimension": best,
                    "label": robustness_label(same)},
        "note": MULTIVERSE_NOTE,
    }


def curve_svg(curve):
    """The specification curve drawn as SVG text (no plotting library): specifications sorted by effect, intervals as
    lines, the preregistered specification filled, a zero line. Byte-stable (fixed 2-decimal coordinates)."""
    from html import escape  # (xml.sax.saxutils would import urllib.request and ssl)
    rows = sorted((s for s in curve["specifications"] if s["estimate"] is not None),
                  key=lambda s: (s["estimate"], s["id"]))
    w, h, left, top, bottom = 720.0, 360.0, 60.0, 40.0, 320.0
    ys = [0.0] + [s["estimate"] for s in rows] + [v for s in rows for v in s["interval"] if v is not None]
    lo, hi = min(ys), max(ys)
    if hi == lo:
        lo, hi = lo - 1.0, hi + 1.0

    def y(v):
        return bottom - (v - lo) / (hi - lo) * (bottom - top)
    step = (w - left - 20.0) / max(1, len(rows))
    s = curve["summary"]
    title = (f"{curve['entry']} {curve['primary']}: {s['label']}, same sign {s['same_sign_share']:.3f}, "
             f"significant {s['significant_share']:.3f}, n = {s['n']}")
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:.0f}" height="{h:.0f}" viewBox="0 0 {w:.0f} {h:.0f}">',
             f'<title>{escape(title)}</title>',
             f'<text x="{left:.2f}" y="20.00" font-family="sans-serif" font-size="12">{escape(title)}</text>',
             f'<line x1="{left:.2f}" y1="{y(0.0):.2f}" x2="{w - 20:.2f}" y2="{y(0.0):.2f}" stroke="#888" '
             'stroke-dasharray="4 3"/>',
             f'<text x="4.00" y="{y(hi) + 4:.2f}" font-family="sans-serif" font-size="10">{hi:.3g}</text>',
             f'<text x="4.00" y="{y(lo) + 4:.2f}" font-family="sans-serif" font-size="10">{lo:.3g}</text>']
    for k, r in enumerate(rows):
        x = left + step * (k + 0.5)
        a, b = r["interval"]
        if a is not None and b is not None:
            parts.append(f'<line x1="{x:.2f}" y1="{y(a):.2f}" x2="{x:.2f}" y2="{y(b):.2f}" stroke="#9ab"/>')
        fill = "#c33" if r["preregistered"] else ("#246" if r["significant"] else "#fff")
        parts.append(f'<circle cx="{x:.2f}" cy="{y(r["estimate"]):.2f}" r="3.00" fill="{fill}" stroke="#246">'
                     f'<title>{escape(r["id"])}{" (preregistered)" if r["preregistered"] else ""}</title></circle>')
    parts.append(f'<text x="{left:.2f}" y="{h - 12:.2f}" font-family="sans-serif" font-size="10">'
                 f'{escape(MULTIVERSE_NOTE)}</text>')
    return "\n".join(parts + ["</svg>"]) + "\n"


def multiverse_main(argv):
    """python -I scripts/experiments/stats.py multiverse <results_dir> --declaration FILE [--out SUBDIR] [--json].
    Writes multiverse-<primary>.json and .svg inside the results folder only; exit 2 on any refusal, nothing written."""
    import argparse
    import hashlib
    import json
    from pathlib import Path
    ap = argparse.ArgumentParser(prog="stats.py multiverse", description="Specification curve of a frozen primary")
    ap.add_argument("results_dir")
    ap.add_argument("--declaration", required=True)
    ap.add_argument("--out")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)

    def refuse(why):
        print(f"error: {why}", file=sys.stderr)
        return 2
    results = Path(a.results_dir).resolve()
    if not results.is_dir():
        return refuse(f"results folder {a.results_dir} does not exist")
    out = (results / a.out).resolve() if a.out else results
    if out != results and results not in out.parents:
        return refuse("the output must be inside the entry's results folder")
    try:
        decl = json.loads(Path(a.declaration).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        return refuse(f"declaration unreadable: {e}")
    if not isinstance(decl, dict) or not isinstance(decl.get("raw"), str):
        return refuse("declaration names no raw table")
    raw_path = (results / decl["raw"]).resolve()
    if results not in raw_path.parents or not raw_path.is_file():
        return refuse(f"raw table {decl['raw']} missing from the results folder")
    raw_bytes = raw_path.read_bytes()
    if hashlib.sha256(raw_bytes).hexdigest() != decl.get("raw_sha256"):
        return refuse("raw table sha256 differs from the declaration (copied from the run's manifest)")
    try:
        raw = json.loads(raw_bytes.decode("utf-8"))
    except ValueError as e:
        return refuse(f"raw table is not JSON: {e}")
    if not isinstance(raw, dict) or raw.get("schema") != "mg.multiverse.raw/1":
        return refuse("raw table schema is not mg.multiverse.raw/1")
    rows = raw.get("rows")
    problems = validate_multiverse(decl, rows)
    if problems:
        return refuse("; ".join(problems))
    frozen, source = decl.get("frozen_estimate"), "declaration"
    result_path = results / "result.json"
    if result_path.is_file():
        try:
            stored = (json.loads(result_path.read_text(encoding="utf-8")).get("primary") or {}).get("estimate")
        except (OSError, ValueError, AttributeError):
            stored = None
        if not (isinstance(stored, (int, float)) and math.isfinite(stored)):
            return refuse("result.json holds no numeric primary.estimate")
        if frozen is not None and frozen != stored:
            return refuse("frozen_estimate in the declaration differs from result.json")
        frozen, source = stored, "result.json"
    if frozen is None:
        return refuse("no frozen estimate: no result.json and no frozen_estimate in the declaration")
    curve = specification_curve(decl, rows, frozen, source)
    out.mkdir(parents=True, exist_ok=True)
    stem = f"multiverse-{decl['primary']}"
    text = json.dumps(curve, indent=2, sort_keys=True, allow_nan=False) + "\n"
    (out / f"{stem}.json").write_bytes(text.encode("utf-8"))
    (out / f"{stem}.svg").write_bytes(curve_svg(curve).encode("utf-8"))
    s = curve["summary"]
    print(text if a.json else f"{decl['entry']} {decl['primary']}: {s['label']} (same sign {s['same_sign_share']:.3f}, "
          f"significant {s['significant_share']:.3f}, {s['n']} specifications{', sampled' if curve['sampled'] else ''})")
    return 0


# ---------------------------------------------------------------------------------------------------------------------
# Construct validity (MG-718, R6-146; Cronbach and Meehl 1955, doi:10.1037/h0040957; Campbell and Fiske 1959,
# doi:10.1037/h0046016). Known groups (AUC, Cliff's delta), monotonicity across planted levels, the Spearman matrix of
# song-level metric values, Jacobi eigenvalues, average-linkage clustering, the effective number of metrics and the
# multitrait-multimethod summary. Resampling and Spearman are the package's own (cluster_bootstrap_ci, spearman).
# ---------------------------------------------------------------------------------------------------------------------
MAX_UNKNOWN_SHARE = 0.2   # a metric unknown on more songs than this is left out of the matrix
REDUNDANT_RHO = 0.8       # |rho| at or above which metrics fall into one redundancy cluster
DEAD_ZONE_TOL = 1e-12


def auc_mann_whitney(high, low):
    """P(high > low) + 0.5 P(tie) over every (high, low) pair (Mann-Whitney U / (n1 n2)); nan without a pair."""
    h, lo = _finite(high), _finite(low)
    if not h or not lo:
        return NAN
    wins = sum((a > b) + 0.5 * (a == b) for a in h for b in lo)
    return wins / (len(h) * len(lo))


def cliffs_delta(high, low):
    """Cliff's delta = P(high > low) - P(high < low) = 2 AUC - 1."""
    return 2.0 * auc_mann_whitney(high, low) - 1.0


def _grouped(units, fn):
    return fn([v for g, v in units if g == "high"], [v for g, v in units if g == "low"])


def known_groups(groups, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Known-groups rows for one metric. groups: [(song, high_values, low_values)]. AUC and Cliff's delta with
    song-cluster bootstrap intervals (songs, then values inside each drawn song)."""
    clusters = [[("high", float(v)) for v in _finite(h)] + [("low", float(v)) for v in _finite(lo)]
                for _, h, lo in groups]
    clusters = [c for c in clusters if c]
    auc = cluster_bootstrap_ci(clusters, lambda u: _grouped(u, auc_mann_whitney), resamples, seed, level, "auc")
    delta = cluster_bootstrap_ci(clusters, lambda u: _grouped(u, cliffs_delta), resamples, seed, level, "cliffs_delta")
    for row in (auc, delta):
        row["method"] = "mann_whitney_auc with cluster_bootstrap_ci (songs)"
        if len(clusters) < 2:
            row.update(interval=[NAN, NAN], reason="fewer than 2 songs: interval not estimable")
    return {"auc": auc, "cliffs_delta": delta, "n_songs": len(clusters), "n_dropped_songs": len(groups) - len(clusters)}


def _pairs_rho(units):
    return spearman([a for a, _ in units], [b for _, b in units])


def monotonicity(rows, direction=1, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Monotonicity of one metric across planted levels. rows: [(song, level, value)]; direction +1 when the value
    should rise with the level, -1 when it should fall. Spearman rho of (level, value) with a song-cluster bootstrap
    interval, the isotonic violations (adjacent levels of a song moving against the direction) and the dead zones
    (adjacent levels whose across-song mean values differ by at most DEAD_ZONE_TOL)."""
    by_song = {}
    for song, lvl, v in rows:
        if v is not None and math.isfinite(v):
            by_song.setdefault(str(song), {}).setdefault(int(lvl), []).append(float(v))
    clusters = [[(lvl, x) for lvl in sorted(s) for x in s[lvl]] for _, s in sorted(by_song.items())]
    row = cluster_bootstrap_ci(clusters, _pairs_rho, resamples, seed, level, "spearman_rho")
    row["method"] = "spearman with cluster_bootstrap_ci (songs)"
    if _undefined(row["estimate"]):
        row["reason"] = "rho not estimable (constant level or value)"
    elif len(clusters) < 2:
        row.update(interval=[NAN, NAN], reason="fewer than 2 songs: interval not estimable")
    violations = []
    for song, s in sorted(by_song.items()):
        lv = sorted(s)
        for a, b in zip(lv, lv[1:]):
            if direction * (mean(s[b]) - mean(s[a])) < 0:
                violations.append([song, a, b])
    levels = sorted({lvl for s in by_song.values() for lvl in s})
    means = {lvl: mean([mean(s[lvl]) for s in by_song.values() if lvl in s]) for lvl in levels}
    dead = [[a, b] for a, b in zip(levels, levels[1:]) if abs(means[b] - means[a]) <= DEAD_ZONE_TOL]
    return {"rho": row, "violations": len(violations), "violation_pairs": violations, "dead_zones": dead,
            "level_means": [[lvl, means[lvl]] for lvl in levels], "n_songs": len(clusters), "direction": direction}


def pearson_r(x, y):
    """Pearson r (secondary only; the matrix uses Spearman); nan when the lengths differ or a side is constant."""
    if len(x) != len(y) or len(set(x)) < 2 or len(set(y)) < 2:
        return NAN
    mx, my = sum(x) / len(x), sum(y) / len(y)
    num = sum((a - mx) * (b - my) for a, b in zip(x, y))
    return num / math.sqrt(sum((a - mx) ** 2 for a in x) * sum((b - my) ** 2 for b in y))


def correlation_matrix(table, max_unknown=MAX_UNKNOWN_SHARE, with_pearson=False):
    """Spearman matrix of song-level values. table: {metric: {song: value or None}}. Pairwise deletion with the count
    per pair; a metric unknown (missing or None) on more than max_unknown of the songs, or constant, is excluded and
    listed. Metrics sorted by name."""
    songs = sorted({s for col in table.values() for s in col})
    keep, excluded = [], []
    for m in sorted(table):
        known = {s: float(v) for s, v in table[m].items() if v is not None and math.isfinite(v)}
        share = 1.0 - len(known) / len(songs) if songs else 1.0
        if share > max_unknown:
            excluded.append({"metric": m, "reason": "unknown on more than 20% of songs", "unknown_share": share})
        elif len(set(known.values())) < 2:
            excluded.append({"metric": m, "reason": "constant", "unknown_share": share})
        else:
            keep.append((m, known))
    k = len(keep)
    rho = [[1.0 if i == j else NAN for j in range(k)] for i in range(k)]
    n = [[len(keep[i][1]) if i == j else 0 for j in range(k)] for i in range(k)]
    pr = [[1.0 if i == j else NAN for j in range(k)] for i in range(k)] if with_pearson else None
    for i in range(k):
        for j in range(i + 1, k):
            common = sorted(set(keep[i][1]) & set(keep[j][1]))
            x, y = [keep[i][1][s] for s in common], [keep[j][1][s] for s in common]
            rho[i][j] = rho[j][i] = spearman(x, y) if len(common) >= 2 else NAN
            n[i][j] = n[j][i] = len(common)
            if with_pearson:
                pr[i][j] = pr[j][i] = pearson_r(x, y) if len(common) >= 2 else NAN
    out = {"metrics": [m for m, _ in keep], "rho": rho, "n": n, "excluded": excluded, "n_songs": len(songs)}
    if with_pearson:
        out["pearson"] = pr
    return out


def jacobi_eigenvalues(matrix, tol=1e-14, max_sweeps=100):
    """Eigenvalues of a symmetric matrix by cyclic Jacobi rotations (Golub and Van Loan, sect. 8.5), largest first."""
    a = [[float(v) for v in row] for row in matrix]
    k = len(a)
    scale = math.sqrt(sum(v * v for row in a for v in row)) or 1.0
    for _ in range(max_sweeps):
        off = math.sqrt(sum(a[i][j] ** 2 for i in range(k) for j in range(k) if i != j))
        if off <= tol * scale:
            break
        for p in range(k - 1):
            for q in range(p + 1, k):
                if a[p][q] == 0.0:
                    continue
                theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q])
                t = (1.0 if theta >= 0 else -1.0) / (abs(theta) + math.sqrt(theta * theta + 1.0))
                c = 1.0 / math.sqrt(t * t + 1.0)
                s = t * c
                for r in range(k):  # A <- A J (columns p, q), then J^T A (rows p, q)
                    arp, arq = a[r][p], a[r][q]
                    a[r][p], a[r][q] = c * arp - s * arq, s * arp + c * arq
                for r in range(k):
                    apr, aqr = a[p][r], a[q][r]
                    a[p][r], a[q][r] = c * apr - s * aqr, s * apr + c * aqr
    return sorted((a[i][i] for i in range(k)), reverse=True)


def average_linkage(names, rho):
    """Agglomerative clustering, average linkage on the distance 1 - |rho| (undefined rho = distance 1). Returns the
    merges [(members_a, members_b, height)] in order; ties merge the pair whose first member sorts first."""
    idx = {m: i for i, m in enumerate(names)}

    def dist(a, b):
        r = rho[idx[a]][idx[b]]
        return 1.0 if _undefined(r) else 1.0 - abs(r)
    clusters, merges = [[m] for m in sorted(names)], []
    while len(clusters) > 1:
        best = None
        for i in range(len(clusters)):
            for j in range(i + 1, len(clusters)):
                d = mean([dist(a, b) for a in clusters[i] for b in clusters[j]])
                key = (d, sorted(clusters[i] + clusters[j])[0], clusters[i][0], clusters[j][0])
                if best is None or key < best[0]:
                    best = (key, i, j, d)
        _, i, j, d = best
        merged = sorted(clusters[i] + clusters[j])
        merges.append((list(clusters[i]), list(clusters[j]), d))
        clusters = [c for k, c in enumerate(clusters) if k not in (i, j)] + [merged]
        clusters.sort()
    return merges


def clusters_at(names, rho, min_abs_rho=REDUNDANT_RHO):
    """Redundancy clusters: average-linkage merges up to the height 1 - min_abs_rho, sorted."""
    groups = {m: [m] for m in names}
    for a, b, h in average_linkage(names, rho):
        if h > 1.0 - min_abs_rho + 1e-12:
            break
        merged = sorted(a + b)
        for m in merged:
            groups[m] = merged
    return sorted({tuple(g) for g in groups.values()})


def effective_number(names, rho):
    """Effective number of metrics: participation ratio (sum lambda)^2 / sum lambda^2 of the Spearman matrix
    eigenvalues (primary), the Kaiser count (lambda > 1) and the cluster count at |rho| >= 0.8."""
    filled = [[0.0 if _undefined(v) else v for v in row] for row in rho]
    eig = jacobi_eigenvalues(filled)
    s2 = sum(v * v for v in eig)
    return {"participation_ratio": (sum(eig) ** 2 / s2) if s2 > 0 else NAN,
            "kaiser": sum(1 for v in eig if v > 1.0 + 1e-12), "clusters_08": len(clusters_at(names, rho)),
            "eigenvalues": eig}


def effective_number_ci(table, resamples=BOOTSTRAP_RESAMPLES, seed=BOOTSTRAP_SEED, level=0.95):
    """Participation ratio with a song-cluster bootstrap interval: songs drawn with replacement (each draw is a copy
    of the song's metric vector, keyed apart so pairwise deletion still sees it), matrix and ratio recomputed."""
    songs = sorted({s for col in table.values() for s in col})
    metrics = sorted(table)

    def ratio(units):
        t = {m: {f"{k}:{song}": table[m].get(song) for k, song in enumerate(units)} for m in metrics}
        mat = correlation_matrix(t)
        return effective_number(mat["metrics"], mat["rho"])["participation_ratio"] if len(mat["metrics"]) else NAN
    row = cluster_bootstrap_ci([[s] for s in songs], ratio, resamples, seed, level, "participation_ratio")
    row["method"] = "cluster_bootstrap_ci (songs)"
    return row


def song_means(records):
    """Song-level table {metric: {song: mean}} from rows {song, metric, value} (seeds and engine families averaged);
    a song whose values are all unknown gets None."""
    acc = {}
    for r in records:
        acc.setdefault(r["metric"], {}).setdefault(str(r["song"]), [])
        v = r.get("value")
        if v is not None and math.isfinite(v):
            acc[r["metric"]][str(r["song"])].append(float(v))
    return {m: {s: (mean(v) if v else None) for s, v in col.items()} for m, col in acc.items()}


def mtmm(table, traits, methods):
    """Multitrait-multimethod summary on song-level values (traits = declared constructs, methods = registry
    families): mean convergent (same trait, other method), heterotrait-monomethod and heterotrait-heteromethod Spearman
    correlations and the Campbell-Fiske criteria: (1) convergent > 0; (2) convergent > every heterotrait-heteromethod
    value sharing a metric and the other method; (3) convergent > every heterotrait-monomethod value sharing a metric;
    (4) the heterotrait pattern agrees across blocks (mean Spearman of the block vectors; needs 3 traits)."""
    names = sorted(m for m in table if m in traits and m in methods)
    mat = correlation_matrix({m: table[m] for m in names})
    ix = {m: i for i, m in enumerate(mat["metrics"])}
    ms = mat["metrics"]

    def r(a, b):
        return mat["rho"][ix[a]][ix[b]]
    conv, htmm, hthm = [], [], []
    for i, a in enumerate(ms):
        for b in ms[i + 1:]:
            same_t, same_m = traits[a] == traits[b], methods[a] == methods[b]
            if same_t and not same_m:
                conv.append((a, b))
            elif not same_t and same_m:
                htmm.append((a, b))
            elif not same_t and not same_m:
                hthm.append((a, b))
    c = {"c1": [0, 0], "c2": [0, 0], "c3": [0, 0]}
    for a, b in conv:
        v = r(a, b)
        c["c1"][0] += v > 0
        c["c1"][1] += 1
        for x, y in ((a, b), (b, a)):
            for z in ms:
                if traits[z] == traits[x]:
                    continue
                if methods[z] == methods[y]:       # heterotrait-heteromethod in the row or column of (a, b)
                    c["c2"][0] += v > r(x, z)
                    c["c2"][1] += 1
                elif methods[z] == methods[x]:     # heterotrait-monomethod sharing x
                    c["c3"][0] += v > r(x, z)
                    c["c3"][1] += 1
    tr = sorted({traits[m] for m in ms})
    blocks = {}
    for a in ms:
        for b in ms:
            if traits[a] < traits[b]:
                key = tuple(sorted((methods[a], methods[b])))
                blocks.setdefault(key, {})[(traits[a], traits[b])] = r(a, b)
    pairs = [(t1, t2) for i, t1 in enumerate(tr) for t2 in tr[i + 1:]]
    vecs = [[blk[p] for p in pairs] for _, blk in sorted(blocks.items()) if all(p in blk for p in pairs)]
    if len(tr) < 3 or len(vecs) < 2:
        c4 = {"not_estimable": "needs at least 3 traits and 2 complete blocks"}
    else:
        agree = [spearman(vecs[i], vecs[j]) for i in range(len(vecs)) for j in range(i + 1, len(vecs))]
        agree = [v for v in agree if not _undefined(v)]
        c4 = {"mean_rho": mean(agree) if agree else NAN, "blocks": len(vecs)}

    def avg(pairs_):
        vals = [r(a, b) for a, b in pairs_ if not _undefined(r(a, b))]
        return mean(vals) if vals else NAN
    return {"metrics": ms, "excluded": mat["excluded"], "convergent_mean": avg(conv), "htmm_mean": avg(htmm),
            "hthm_mean": avg(hthm), "counts": {"convergent": len(conv), "htmm": len(htmm), "hthm": len(hthm)},
            "criteria": {"c1": {"passed": c["c1"][0], "total": c["c1"][1]},
                         "c2": {"passed": c["c2"][0], "total": c["c2"][1]},
                         "c3": {"passed": c["c3"][0], "total": c["c3"][1]}, "c4": c4}}


def levels_rows(docs, construct, metric):
    """[(song, level, value)] from `studio validity levels --json` documents (song table: construct -> metric ->
    one value per level, aligned with `levels`)."""
    out = []
    for d in docs:
        series = ((d.get("song") or {}).get(construct) or {}).get(metric)
        if series is None:
            continue
        for lvl, v in zip(d.get("levels") or [], series):
            out.append((d.get("song_id"), lvl, v))
    return out


def matrix_table(docs):
    """Song-level table {metric: {song: mean}} from `studio validity matrix --json` documents (several documents of
    one song, e.g. seeds or engine families, are averaged)."""
    recs = []
    for d in docs:
        for m, v in zip(d.get("columns") or [], (d.get("song") or {}).get("values") or []):
            recs.append({"song": d.get("song_id"), "metric": m, "value": v})
    return song_means(recs)


# ---------------------------------------------------------------------------------------------------------------------
# Validation (MG-721, R6-127). The methods an entry may name (`methods`, `fallback`) are exactly VALIDATED_METHODS.
# `stats.py validate` runs every reference file of tests/r6/stats/reference/ (written by the separate enumeration
# script tests/r6/stats/stats_reference.py or taken from published worked examples) against the package and writes
# scripts/experiments/validated_methods.json; the cluster bootstrap also needs the coverage simulation below, which
# sets the smallest number of clusters the runner accepts. Functions not listed (BCa, Newcombe intervals, Fisher-z
# TOST, the participation ratio) are not validated and an entry naming them is refused.
# ---------------------------------------------------------------------------------------------------------------------
VALIDATED_METHODS = {  # id -> the package function it names
    "exact_mcnemar": "mcnemar_exact", "exact_binomial": "binomial_exact", "sign_test": "sign_test",
    "wilcoxon_signed_rank_exact": "wilcoxon_signed_rank", "hodges_lehmann": "hodges_lehmann",
    "percentile_bootstrap_ci": "percentile_bootstrap_ci", "cluster_bootstrap_ci": "cluster_bootstrap_ci",
    "cluster_mean_t": "cluster_mean_t", "holm": "holm", "bh_fdr": "bh", "wilson_ci": "wilson",
    "rule_of_three": "rule_of_three", "spearman": "spearman", "kendall_tau_b": "kendall_tau_b", "tost": "tost_paired",
    "mann_whitney_auc": "auc_mann_whitney", "permutation_test": "permutation_test", "fisher_exact": "fisher_exact",
    "icc_oneway": "icc1", "cohen_kappa": "cohen_kappa"}
TOLERANCE = {"closed": 1e-6, "resampled": 0.01}
COVERAGE_TARGET = 0.93
CLUSTER_BOOTSTRAPS = []  # cluster count of every two-stage cluster bootstrap; the runner clears and checks it


def _tails(probs, observed):
    """(two-sided, greater, less) p of an observed outcome from {outcome: probability}; two-sided sums the outcomes
    no more likely than the observed one (relative tolerance 1e-7, as R's binom.test and fisher.test)."""
    p_obs = probs[observed]
    two = sum(p for p in probs.values() if p <= p_obs * (1 + 1e-7))
    return (min(1.0, two), min(1.0, sum(p for x, p in probs.items() if x >= observed)),
            min(1.0, sum(p for x, p in probs.items() if x <= observed)))


def binomial_exact(k, n, p0=0.5):
    """Exact binomial test of k successes in n trials against the registered rate p0."""
    if n <= 0 or not 0 <= k <= n:
        return {"k": k, "n": n, "p0": p0, "p_two_sided": NAN, "p_greater": NAN, "p_less": NAN, "reason": "no trials"}
    probs = {i: math.comb(n, i) * p0 ** i * (1 - p0) ** (n - i) for i in range(n + 1)}
    two, greater, less = _tails(probs, k)
    return {"k": k, "n": n, "p0": p0, "p_two_sided": two, "p_greater": greater, "p_less": less}


def fisher_exact(a, b, c, d):
    """Fisher's exact test on the 2x2 table [[a, b], [c, d]], conditional on its margins; p_greater tests an odds
    ratio above 1 (large a)."""
    r1, c1, n = a + b, a + c, a + b + c + d
    total = math.comb(n, c1)
    probs = {x: math.comb(r1, x) * math.comb(n - r1, c1 - x) / total
             for x in range(max(0, c1 - (n - r1)), min(r1, c1) + 1)}
    two, greater, less = _tails(probs, a)
    return {"table": [[a, b], [c, d]], "p_two_sided": two, "p_greater": greater, "p_less": less}


def rule_of_three(events, n):
    """Upper 95% bound 3 / n for a proportion with zero events in n (Hanley and Lippman-Hand 1983)."""
    if n <= 0:
        return {"upper": NAN, "n": n, "reason": "no units"}
    if events:
        return {"upper": NAN, "n": n, "reason": "not applicable: events observed"}
    return {"upper": 3.0 / n, "n": n}


def cohen_kappa(rater1, rater2):
    """Cohen's kappa (1960) for two raters over the same items: (po - pe) / (1 - pe); undefined when pe = 1."""
    pairs = list(zip(rater1, rater2))
    n = len(pairs)
    if not n:
        return {"kappa": NAN, "po": NAN, "pe": NAN, "n": 0, "reason": "no items"}
    po = sum(x == y for x, y in pairs) / n
    cats = sorted({x for p in pairs for x in p}, key=str)
    pe = sum((sum(x == c for x, _ in pairs) / n) * (sum(y == c for _, y in pairs) / n) for c in cats)
    if pe >= 1.0:
        return {"kappa": NAN, "po": po, "pe": pe, "n": n, "reason": "expected agreement 1 (one category)"}
    return {"kappa": (po - pe) / (1 - pe), "po": po, "pe": pe, "n": n}


def _betacf(a, b, x):
    """Continued fraction of the incomplete beta function (modified Lentz; Press et al., Numerical Recipes 6.4)."""
    tiny, qab, qap, qam = 1e-300, a + b, a + 1.0, a - 1.0
    c, d = 1.0, 1.0 - qab * x / qap
    d = 1.0 / (d if abs(d) > tiny else tiny)
    h = d
    for m in range(1, 1000):
        m2 = 2 * m
        for aa in (m * (b - m) * x / ((qam + m2) * (a + m2)), -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2))):
            d = 1.0 + aa * d
            d = 1.0 / (d if abs(d) > tiny else tiny)
            c = 1.0 + aa / c
            c = c if abs(c) > tiny else tiny
            h *= d * c
        if abs(d * c - 1.0) < 1e-15:
            break
    return h


def _betai(a, b, x):
    """Regularized incomplete beta I_x(a, b)."""
    if x <= 0.0:
        return 0.0
    if x >= 1.0:
        return 1.0
    front = math.exp(math.lgamma(a + b) - math.lgamma(a) - math.lgamma(b) + a * math.log(x) + b * math.log1p(-x))
    if x < (a + 1.0) / (a + b + 2.0):
        return front * _betacf(a, b, x) / a
    return 1.0 - front * _betacf(b, a, 1.0 - x) / b


def t_sf(t, df):
    """P(T >= t) for Student's t with df degrees of freedom."""
    tail = 0.5 * _betai(df / 2.0, 0.5, df / (df + t * t))
    return tail if t >= 0 else 1.0 - tail


def cluster_mean_t(clusters, mu=0.0):
    """t test of the cluster means against mu (one value per cluster, df = clusters - 1); for few clusters, where
    the cluster bootstrap is not validated."""
    means = [mean(c) for c in (_finite(c) for c in clusters) if c]
    k = len(means)
    out = {"clusters": k, "mean": mean(means) if means else NAN, "df": k - 1, "t": NAN, "p_two_sided": NAN,
           "p_greater": NAN, "p_less": NAN}
    if k < 2:
        return dict(out, reason="fewer than 2 clusters")
    sd = math.sqrt(sum((m - out["mean"]) ** 2 for m in means) / (k - 1))
    if sd == 0.0:
        return dict(out, reason="no variation between cluster means")
    t = (out["mean"] - mu) / (sd / math.sqrt(k))
    g, l = t_sf(t, k - 1), t_sf(-t, k - 1)
    return dict(out, t=t, sd=sd, p_two_sided=min(1.0, 2.0 * min(g, l)), p_greater=g, p_less=l)


def _fields(result, names):
    return {n: result[n] for n in names}


def _row_interval(row):
    return {"estimate": row["estimate"], "low": row["interval"][0], "high": row["interval"][1]}


# How a reference case calls the package: id -> f(args) -> {output: value}. Each reference file's `expect` names
# a subset of these outputs.
REFERENCE_CALLS = {
    "exact_mcnemar": lambda a: {"p": mcnemar_exact(a["b"], a["c"], a.get("alternative", "two-sided"))},
    "exact_binomial": lambda a: _fields(binomial_exact(a["k"], a["n"], a["p0"]), ("p_two_sided", "p_greater", "p_less")),
    "sign_test": lambda a: _fields(sign_test(a["diffs"]), ("n", "p_two_sided", "p_greater", "p_less")),
    "wilcoxon_signed_rank_exact": lambda a: _fields(wilcoxon_signed_rank(a["diffs"]),
                                                    ("w_plus", "p_two_sided", "p_greater", "p_less")),
    "hodges_lehmann": lambda a: {"estimate": hodges_lehmann(a["diffs"], resamples=1)["estimate"]},
    "percentile_bootstrap_ci": lambda a: _row_interval(percentile_bootstrap_ci(a["units"])),
    "cluster_bootstrap_ci": lambda a: _row_interval(cluster_bootstrap_ci(a["clusters"])),
    "cluster_mean_t": lambda a: _fields(cluster_mean_t(a["clusters"], a.get("mu", 0.0)),
                                        ("t", "df", "p_two_sided", "p_greater", "p_less")),
    "holm": lambda a: {"adjusted_p": [r["adjusted_p"] for r in holm(list(enumerate(a["p"])), a.get("alpha", 0.05))],
                       "rejected": sum(r["rejected"] for r in holm(list(enumerate(a["p"])), a.get("alpha", 0.05)))},
    "bh_fdr": lambda a: {"adjusted_p": [r["adjusted_p"] for r in bh(list(enumerate(a["p"])), a.get("q", 0.05))],
                         "rejected": sum(r["rejected"] for r in bh(list(enumerate(a["p"])), a.get("q", 0.05)))},
    "wilson_ci": lambda a: dict(zip(("low", "high"), wilson(a["k"], a["n"]))),
    "rule_of_three": lambda a: {"upper": rule_of_three(a["events"], a["n"])["upper"]},
    "spearman": lambda a: {"rho": spearman(a["x"], a["y"])},
    "kendall_tau_b": lambda a: {"tau_b": kendall_tau_b(a["x"], a["y"])},
    "tost": lambda a: _fields(tost_paired(a["diffs"], a["margin"]), ("p_lower", "p_upper", "p_tost", "interval90")),
    "mann_whitney_auc": lambda a: {"auc": auc_mann_whitney(a["high"], a["low"])},
    "permutation_test": lambda a: {"p_two_sided": permutation_test(a["diffs"])["p_two_sided"]},
    "fisher_exact": lambda a: _fields(fisher_exact(*a["table"]), ("p_two_sided", "p_greater", "p_less")),
    "icc_oneway": lambda a: {"icc": icc1(a["groups"], resamples=1)["estimate"]},
    "cohen_kappa": lambda a: {"kappa": cohen_kappa(a["rater1"], a["rater2"])["kappa"]},
}


def _close(got, want, tol):
    if isinstance(want, list):
        return isinstance(got, (list, tuple)) and len(got) == len(want) and all(
            _close(g, w, tol) for g, w in zip(got, want))
    if want is None:
        return _undefined(got)
    return isinstance(got, (int, float)) and not _undefined(got) and abs(got - want) <= tol


def _mass_check(dist, limit, tail):
    """A resampled limit is right when the exact resampling distribution puts the nominal tail at it: the exact
    P(stat < limit) - 0.01 <= tail <= P(stat <= limit) + 0.01. dist: [[value, probability], ...]."""
    below = sum(p for v, p in dist if v < limit - 1e-12)
    at_or_below = sum(p for v, p in dist if v <= limit + 1e-12)
    tol = TOLERANCE["resampled"]
    return below - tol <= tail <= at_or_below + tol, below, at_or_below


def check_reference(doc):
    """Failures (list of strings) of one reference file against the package."""
    mid, failures = doc["id"], []
    call = REFERENCE_CALLS.get(mid)
    if call is None or VALIDATED_METHODS.get(mid) != doc.get("function"):
        return [f"{mid}: not a validated id or wrong function {doc.get('function')!r}"]
    for case in doc["cases"]:
        try:
            got = call(case["args"])
        except Exception as ex:  # a crash is a failed case, reported with its type
            failures.append(f"{case['name']}: {type(ex).__name__}: {ex}")
            continue
        tol = case.get("tolerance", TOLERANCE["closed"])
        for key, want in case.get("expect", {}).items():
            if not _close(got.get(key), want, tol):
                failures.append(f"{case['name']}: {key} = {got.get(key)!r}, expected {want!r} (tolerance {tol:g})")
        if "exact_distribution" in case:  # resampled limits against the enumerated resampling distribution
            for key, tail in (("low", 0.025), ("high", 0.975)):
                ok, below, at = _mass_check(case["exact_distribution"], got[key], tail)
                if not ok:
                    failures.append(f"{case['name']}: {key} = {got[key]!r} has exact mass [{below:.4f}, {at:.4f}] "
                                    f"below it, nominal {tail}")
    return failures


# The coverage simulation (FR-007): 2 statistics x 2 ICCs x 4 cluster counts, 1,000 replications of clusters of 10
# units, each with a 999-resample cluster bootstrap 95% interval; plus a case-level Wilson interval on the D4 cell.
SIM_SEED, SIM_REPS, SIM_RESAMPLES, SIM_CLUSTER_SIZE, SIM_WORKERS = 20261203, 1000, 999, 10, 4
SIM_KS, SIM_ICCS, SIM_STATS = (8, 12, 16, 24), (0.1, 0.3), ("proportion", "shift")
SIM_TRUTH = {"proportion": 0.3, "shift": 0.5}


def sim_cells():
    return [{"cell": i, "statistic": s, "icc": icc, "k": k} for i, (s, icc, k) in
            enumerate((s, icc, k) for s in SIM_STATS for icc in SIM_ICCS for k in SIM_KS)]


def sim_replication(cell, rep, resamples=SIM_RESAMPLES):
    """(cluster bootstrap covers the truth, case-level Wilson covers it or None) for one replication."""
    seed = SIM_SEED + 100003 * cell["cell"] + rep
    rng, icc, truth = random.Random(seed), cell["icc"], SIM_TRUTH[cell["statistic"]]
    if cell["statistic"] == "proportion":  # beta-binomial clusters: ICC = 1 / (a + b + 1)
        s = 1.0 / icc - 1.0
        rates = [rng.betavariate(truth * s, (1 - truth) * s) for _ in range(cell["k"])]
        clusters = [[1.0 if rng.random() < p else 0.0 for _ in range(SIM_CLUSTER_SIZE)] for p in rates]
    else:  # normal cluster effect (variance ICC) plus unit error (variance 1 - ICC)
        effects = [rng.gauss(0.0, math.sqrt(icc)) for _ in range(cell["k"])]
        clusters = [[truth + u + rng.gauss(0.0, math.sqrt(1 - icc)) for _ in range(SIM_CLUSTER_SIZE)]
                    for u in effects]
    row = cluster_bootstrap_ci(clusters, resamples=resamples, seed=seed)
    lo, hi = row["interval"]
    hit = not _undefined(lo) and lo <= truth <= hi
    wilson_hit = None
    if cell["statistic"] == "proportion":
        units = [x for c in clusters for x in c]
        wl, wh = wilson(int(sum(units)), len(units))
        wilson_hit = wl <= truth <= wh
    return hit, wilson_hit


def _sim_chunk(job):
    cell, first, last = job
    return cell["cell"], first, [sim_replication(cell, r) for r in range(first, last)]


def coverage(hits):
    c = hits.count("1") / len(hits)
    return c, math.sqrt(c * (1 - c) / len(hits))


def min_validated_clusters(cells, target=COVERAGE_TARGET):
    """Smallest simulated k such that every cell at that k and at every larger k reaches the target; None if none."""
    best = None
    for k in sorted({c["k"] for c in cells}, reverse=True):
        if all(c["coverage"] >= target for c in cells if c["k"] >= k):
            best = k
        else:
            break
    return best


def summarise_simulation(cells, wilson_hits):
    for c in cells:
        c["coverage"], c["mc_se"] = coverage(c["hits"])
        c["truth"] = SIM_TRUTH[c["statistic"]]
    wc, wse = coverage(wilson_hits)
    return {"schema": "mg.stats.cluster_bootstrap_coverage/1", "seed": SIM_SEED, "replications": SIM_REPS,
            "resamples": SIM_RESAMPLES, "cluster_size": SIM_CLUSTER_SIZE, "threshold": COVERAGE_TARGET,
            "workers": SIM_WORKERS, "seed_rule": "seed + 100003 * cell + replication (data and bootstrap)",
            "cells": cells, "min_clusters": min_validated_clusters(cells),
            "wilson_d4": {"statistic": "proportion", "k": 8, "icc": 0.3, "method": "wilson_ci (case level)",
                          "hits": wilson_hits, "coverage": wc, "mc_se": wse,
                          "flag": "miscalibrated" if wc < COVERAGE_TARGET else "calibrated"}}


def run_simulation(workers=SIM_WORKERS, reps=SIM_REPS):
    import multiprocessing
    cells = sim_cells()
    jobs = [(c, f, min(f + 50, reps)) for c in cells for f in range(0, reps, 50)]
    hits = {c["cell"]: [None] * reps for c in cells}
    wilson_hits = [None] * reps
    d4 = next(c["cell"] for c in cells if (c["statistic"], c["k"], c["icc"]) == ("proportion", 8, 0.3))
    with multiprocessing.Pool(min(workers, SIM_WORKERS)) as pool:
        for cid, first, res in pool.imap_unordered(_sim_chunk, jobs):
            for i, (h, w) in enumerate(res):
                hits[cid][first + i] = "1" if h else "0"
                if cid == d4:
                    wilson_hits[first + i] = "1" if w else "0"
    for c in cells:
        c["hits"] = "".join(hits[c["cell"]])
    return summarise_simulation(cells, "".join(wilson_hits))


def validated_methods(reference_dir, record):
    """The validated-methods document from the reference files and the simulation record."""
    import json
    from pathlib import Path
    methods = {}
    for mid, fn in VALIDATED_METHODS.items():
        path = Path(reference_dir) / f"{mid}.json"
        try:
            doc = json.loads(path.read_text(encoding="utf-8"))
            failures = check_reference(doc)
            cases = len(doc["cases"])
        except (OSError, ValueError, KeyError) as ex:
            failures, cases = [f"reference file unreadable: {type(ex).__name__}"], 0
        if cases == 0 and not failures:
            failures = ["no reference cases"]
        methods[mid] = {"status": "failed" if failures else "validated", "function": fn,
                        "reference": f"tests/r6/stats/reference/{mid}.json", "cases": cases, "failures": failures}
    k = record.get("min_clusters") if record else None
    cb = methods["cluster_bootstrap_ci"]
    cb["min_clusters"] = k
    cb["coverage_record"] = "tests/r6/stats/cluster_bootstrap_coverage.json"
    if k is None:
        cb["status"] = "failed"
        cb["failures"] = cb["failures"] + ["no simulated cluster count reaches coverage 0.93"]
    w = (record or {}).get("wilson_d4") or {}
    return {"schema": "mg.stats.validated_methods/1",
            "generated_by": "python -I scripts/experiments/stats.py validate (never edited by hand)",
            "methods": methods,
            "notes": {"wilson_ci_clustered": f"case-level Wilson on the D4 shape (80 cases in 8 clusters, ICC 0.3): "
                                             f"coverage {w.get('coverage', NAN):.3f}, {w.get('flag', 'not simulated')}; "
                                             "use a cluster method for clustered units",
                      "not_validated": ["bca_ci", "newcombe intervals (risk_difference, paired_risk_difference)",
                                        "tost_proportions", "tost_paired_proportions", "tost_correlation (Fisher z)",
                                        "participation ratio"]}}


def validate_main(argv):
    import argparse
    import json
    from pathlib import Path
    root = Path(__file__).resolve().parents[2]
    ap = argparse.ArgumentParser(prog="stats.py validate", description="Validate the VALIDATED_METHODS ids (MG-721)")
    ap.add_argument("--simulate", action="store_true", help="re-run the full coverage simulation (<= 4 workers)")
    ap.add_argument("--out", default=str(root / "scripts/experiments/validated_methods.json"))
    ap.add_argument("--reference-dir", default=str(root / "tests/r6/stats/reference"))
    ap.add_argument("--record", default=str(root / "tests/r6/stats/cluster_bootstrap_coverage.json"))
    a = ap.parse_args(argv)
    record_path = Path(a.record)
    try:
        if a.simulate:
            record = run_simulation()
            record_path.write_bytes((json.dumps(record, indent=1, sort_keys=True) + "\n").encode("utf-8"))
        else:
            record = json.loads(record_path.read_text(encoding="utf-8")) if record_path.is_file() else None
        doc = validated_methods(a.reference_dir, record)
        Path(a.out).write_bytes((json.dumps(doc, indent=2, sort_keys=True) + "\n").encode("utf-8"))
    except OSError as e:
        print(f"error: {e}", file=sys.stderr)
        return 2
    for mid, row in doc["methods"].items():
        print(f"{mid}: {row['status']} ({row['cases']} cases)" if row["status"] == "validated"
              else f"{mid}: failed ({row['failures'][0]})")
    k = doc["methods"]["cluster_bootstrap_ci"]["min_clusters"]
    print(f"min_clusters: {k if k is not None else 'none'}")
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
                  "spearman_bootstrap_ci": "percentile_bootstrap_ci", "kendall_tau_b": "kendall_tau_b", "holm": "holm",
                  "sign_test": "sign_test", "permutation_test": "permutation_test",
                  "auc_mann_whitney": "mann_whitney_auc", "known_groups": "mann_whitney_auc",
                  "monotonicity": "spearman", "correlation_matrix": "spearman", "mtmm": "spearman",
                  "effective_number_ci": "cluster_bootstrap_ci",
                  # MG-721: the methods added for validation and the listed ids not logged before
                  "binomial_exact": "exact_binomial", "fisher_exact": "fisher_exact", "rule_of_three": "rule_of_three",
                  "cohen_kappa": "cohen_kappa", "cluster_mean_t": "cluster_mean_t", "tost_paired": "tost",
                  "hodges_lehmann": "hodges_lehmann", "icc1": "icc_oneway", "bh": "bh_fdr",
                  "percentile_bootstrap_ci": "percentile_bootstrap_ci", "cluster_bootstrap_ci": "cluster_bootstrap_ci"}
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
    call.__name__, call.__doc__, call.__wrapped__ = fn.__name__, fn.__doc__, fn  # keeps inspect.signature
    return call


def _quiet(fn):
    def call(*args, **kwargs):
        _depth[0] += 1
        try:
            return fn(*args, **kwargs)
        finally:
            _depth[0] -= 1
    call.__name__, call.__doc__, call.__wrapped__ = fn.__name__, fn.__doc__, fn  # keeps inspect.signature
    return call


for _name, _method in LOGGED_METHODS.items():
    globals()[_name] = _logged(globals()[_name], _method)
for _name in ("power_wilcoxon", "power_sign", "power_mcnemar", "power_tost", "wilson_halfwidth", "newcombe_halfwidth",
              "spearman_halfwidth", "retrodesign", "n_for_power", "mde", "size_entry"):
    globals()[_name] = _quiet(globals()[_name])


if __name__ == "__main__":
    sys.exit(main())
