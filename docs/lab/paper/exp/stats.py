"""Minimal statistics for the paper (no third-party dependencies). Self-test: python -I stats.py"""
import math
import random


def wilson(k, n, z=1.959963984540054):
    if n == 0:
        return (float("nan"), float("nan"))
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0.0, c - h), min(1.0, c + h))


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


def wilcoxon_signed_rank(diffs):
    """Two-sided exact test (via the distribution of W+ over doubled ranks, so ties are handled exactly).
    Zero differences are dropped. Returns dict with n, zeros, W+, p, rank-biserial r."""
    nz = [d for d in diffs if d != 0]
    zeros = len(diffs) - len(nz)
    n = len(nz)
    if n == 0:
        return {"n": 0, "zeros": zeros, "w_plus": 0.0, "p": 1.0, "r": 0.0}
    ranks = _ranks([abs(d) for d in nz])
    r2 = [int(round(2 * r)) for r in ranks]
    total = sum(r2)
    w2 = sum(r for r, d in zip(r2, nz) if d > 0)
    dist = {0: 1}
    for r in r2:
        nd = dict(dist)
        for s, c in dist.items():
            nd[s + r] = nd.get(s + r, 0) + c
        dist = nd
    allc = 2 ** n
    lo = sum(c for s, c in dist.items() if s <= w2) / allc
    hi = sum(c for s, c in dist.items() if s >= w2) / allc
    p = min(1.0, 2 * min(lo, hi))
    rb = (2 * w2 - total) / total  # matched-pairs rank-biserial = (W+ - W-)/(W+ + W-)
    return {"n": n, "zeros": zeros, "w_plus": w2 / 2, "p": p, "r": rb}


def mcnemar_exact(b, c):
    """b = discordant pairs favouring arm 1, c = favouring arm 2. Two-sided exact binomial p."""
    n = b + c
    if n == 0:
        return 1.0
    k = min(b, c)
    tail = sum(math.comb(n, i) for i in range(0, k + 1)) / 2 ** n
    return min(1.0, 2 * tail)


def holm(pvals):
    m = len(pvals)
    order = sorted(range(m), key=lambda i: pvals[i])
    adj = [0.0] * m
    running = 0.0
    for rank, i in enumerate(order):
        running = max(running, min(1.0, (m - rank) * pvals[i]))
        adj[i] = running
    return adj


def spearman(x, y):
    if len(set(x)) < 2 or len(set(y)) < 2:
        return float("nan")
    rx, ry = _ranks(x), _ranks(y)
    mx, my = sum(rx) / len(rx), sum(ry) / len(ry)
    num = sum((a - mx) * (b - my) for a, b in zip(rx, ry))
    den = math.sqrt(sum((a - mx) ** 2 for a in rx) * sum((b - my) ** 2 for b in ry))
    return num / den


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


def bootstrap_ci(values, stat=lambda v: sum(v) / len(v), reps=10000, seed=20261203, alpha=0.05):
    """Percentile bootstrap over units (each value is one independent unit, e.g. a brief mean)."""
    rng = random.Random(seed)
    n = len(values)
    if n == 0:
        return (float("nan"), float("nan"))
    stats = sorted(stat([values[rng.randrange(n)] for _ in range(n)]) for _ in range(reps))
    return (stats[int(alpha / 2 * reps)], stats[int((1 - alpha / 2) * reps) - 1])


def median(v):
    s = sorted(v)
    n = len(s)
    return float("nan") if n == 0 else (s[n // 2] if n % 2 else (s[n // 2 - 1] + s[n // 2]) / 2)


if __name__ == "__main__":
    # Known values: Wilson 0/10 upper ~0.2775; exact Wilcoxon for 10 positive distinct diffs p = 2/1024.
    assert abs(wilson(0, 10)[1] - 0.27753) < 1e-4
    assert abs(wilcoxon_signed_rank(list(range(1, 11)))["p"] - 2 / 1024) < 1e-12
    w = wilcoxon_signed_rank([1, 2, 3, -4, 5, 6, 7, 8])  # W+ = 32, W- = 4; 7 of 256 sign patterns have W- <= 4, two-sided p = 14/256
    assert abs(w["w_plus"] - 32) < 1e-9 and abs(w["p"] - 14 / 256) < 1e-9, w
    assert abs(mcnemar_exact(0, 6) - 0.03125) < 1e-12
    assert holm([0.01, 0.04, 0.03]) == [0.03, 0.06, 0.06]
    assert abs(spearman([1, 2, 3, 4], [10, 20, 30, 40]) - 1) < 1e-12
    assert abs(kendall_tau_b([1, 2, 3], [3, 2, 1]) + 1) < 1e-12
    print("stats self-test ok")
