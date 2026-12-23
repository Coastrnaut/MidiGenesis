"""RP-415: recompute published worked examples for three interval methods. Written from the published definitions; it imports
no project code. Run: python -I check_examples.py  (exit 1 when an example that should match does not)."""
import math
from fractions import Fraction
from statistics import NormalDist, median


def z_of(level):
    return NormalDist().inv_cdf(0.5 + level / 2)


def wilson(k, n, z):
    """The two values p with |k/n - p| = z * sqrt(p(1-p)/n), as roots of a quadratic equation; no continuity correction."""
    a, b, c = 1 + z * z / n, -(2 * k / n + z * z / n), (k / n) ** 2
    root = math.sqrt(b * b - 4 * a * c)
    return (-b - root) / (2 * a), (-b + root) / (2 * a)


def clopper_pearson(k, n, level):
    """Each limit leaves (1 - level)/2 of the binomial probability in its tail; found by halving."""
    def at_most(m, p):
        return sum(math.comb(n, i) * p ** i * (1 - p) ** (n - i) for i in range(m + 1))

    def solve(m, target):  # at_most(m, p) falls as p rises
        lo, hi = 0.0, 1.0
        for _ in range(100):
            mid = (lo + hi) / 2
            lo, hi = (mid, hi) if at_most(m, mid) > target else (lo, mid)
        return lo
    tail = (1 - level) / 2
    return (0.0 if k == 0 else solve(k - 1, 1 - tail)), (1.0 if k == n else solve(k, tail))


def newcombe(e, f, g, h, z, method):
    """Newcombe 1998, p. 2639: e both, f first only, g second only, h neither; difference (f - g)/n."""
    n = e + f + g + h
    p1, p2 = (e + f) / n, (e + g) / n
    (l1, u1), (l2, u2) = wilson(e + f, n, z), wilson(e + g, n, z)
    top, under = e * h - f * g, (e + f) * (g + h) * (e + g) * (f + h)
    if method == 10 and top > 0:
        top = max(top - n / 2, 0)
    phi = top / math.sqrt(under) if under else 0.0
    down = (p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2
    up = (u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2
    return p1 - p2 - math.sqrt(max(down, 0)), p1 - p2 + math.sqrt(max(up, 0))


def hodges_lehmann(differences, level):
    """Exact interval: count in k pair averages from each end. Decimal input is kept exact.
    Returns estimate, low, high, k, achieved level."""
    d = [Fraction(x) for x in differences]
    n = len(d)
    averages = sorted((d[i] + d[j]) / 2 for i in range(n) for j in range(i, n))
    ways = [1] + [0] * len(averages)  # ways[t]: sign patterns with signed-rank sum t
    for rank in range(1, n + 1):
        for t in range(len(averages), rank - 1, -1):
            ways[t] += ways[t - rank]
    k, below = 0, 0  # largest k with P(T <= k - 1) <= (1 - level)/2
    while Fraction(below + ways[k], 2 ** n) <= (1 - Fraction(level)) / 2:
        below += ways[k]
        k += 1
    achieved = float(1 - 2 * Fraction(below, 2 ** n))
    return float(median(averages)), float(averages[k - 1]), float(averages[-k]), k, achieved


X = "1.83 0.50 1.62 2.48 1.68 1.88 1.55 3.06 1.30".split()
Y = "0.878 0.647 0.598 2.05 1.06 1.29 1.06 3.14 1.29".split()
DEPRESSION = [Fraction(y) - Fraction(x) for x, y in zip(X, Y)]
LECTURE = "-4.7 3.7 22.4 23.5 14.4 13.6 8.7 9.1 20.2 6.5 -7.8 10.8 15.6 10.1 -6.9".split()
Z95 = z_of(0.95)

# name, computed, printed, decimals printed, should it match?
ROWS = [
    ("paired m8  20,12,2,16 Newcombe p.2641", newcombe(20, 12, 2, 16, Z95, 8), (0.0618, 0.3242), 4, True),
    ("paired m10 20,12,2,16 Newcombe p.2641", newcombe(20, 12, 2, 16, Z95, 10), (0.0562, 0.3292), 4, True),
    ("paired m8  1,97,1,1   Newcombe p.2641", newcombe(1, 97, 1, 1, Z95, 8), (0.8737, 0.9850), 4, True),
    ("paired m10 1,97,1,1   Newcombe p.2641", newcombe(1, 97, 1, 1, Z95, 10), (0.8736, 0.9850), 4, False),
    ("paired m8  1,1,7,12   ratesci MOVER-W", newcombe(1, 1, 7, 12, Z95, 8), (-0.5017, -0.0361), 4, True),
    ("paired m10 1,1,7,12   ratesci MOVER-NW", newcombe(1, 1, 7, 12, Z95, 10), (-0.5069, -0.0256), 4, True),
    ("paired m10 20,15,6,5  CAMIS", newcombe(20, 15, 6, 5, Z95, 10), (0.002602, 0.369943), 6, True),
    ("HL n=9   Hollander-Wolfe data, Geyer", hodges_lehmann(DEPRESSION, "0.95")[:3], (-0.46, -0.786, -0.010), 3, True),
    ("HL n=15  Geyer notes p.9-10", hodges_lehmann(LECTURE, "0.95")[:3], (9.625, 3.30, 15.15), 3, True),
    ("Wilson 36/154 CAMIS, z = 1.96", wilson(36, 154, 1.96), (0.17390, 0.30659), 5, True),
    ("Wilson 36/154 CAMIS, z = 1.959964", wilson(36, 154, Z95), (0.17390, 0.30659), 5, True),
    ("Wilson 26/200 lower, 90% two-sided, NIST", wilson(26, 200, z_of(0.90))[:1], (0.09577,), 5, True),
    ("Clopper-Pearson 4/20, 90%, NIST", clopper_pearson(4, 20, 0.90), (0.071354, 0.401029), 6, False),
    ("Clopper-Pearson 4/20, 90%, NIST, 5 decimals", clopper_pearson(4, 20, 0.90), (0.071354, 0.401029), 5, True),
    ("Clopper-Pearson 36/154, 95%, CAMIS", clopper_pearson(36, 154, 0.95), (0.169, 0.309), 3, True),
]

if __name__ == "__main__":
    wrong = 0
    for name, got, printed, decimals, expected in ROWS:
        match = all(abs(a - b) <= 0.5 * 10 ** -decimals + 1e-12 for a, b in zip(got, printed))
        wrong += match != expected
        print(f"{'match' if match else 'DIFFERS':8}{name:44} own {', '.join(f'{v:.7f}' for v in got)}  printed {printed}")
    for name, data in (("n=9", DEPRESSION), ("n=15", LECTURE)):
        for level in ("0.90", "0.95"):
            print("HL", name, level, hodges_lehmann(data, level))
    # The neighbouring large-sample rule (Hollander, Wolfe and Chicken, section 3.2, as the test oracle writes it) for contrast.
    for name, data in (("n=9", DEPRESSION), ("n=15", LECTURE)):
        d = [Fraction(x) for x in data]
        n = len(d)
        averages = sorted((d[i] + d[j]) / 2 for i in range(n) for j in range(i, n))
        c = math.floor(n * (n + 1) / 4 - Z95 * math.sqrt(n * (n + 1) * (2 * n + 1) / 24) + 0.5)
        print("large-sample rule", name, c, float(averages[c - 1]), float(averages[-c]))
    print("unexpected:", wrong)
    raise SystemExit(1 if wrong else 0)
