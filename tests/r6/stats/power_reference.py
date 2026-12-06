"""Reference values for the power calculator of scripts/experiments/stats.py (MG-705, R6-121).

  python -I tests/r6/stats/power_reference.py [--write]

Computed here by separate means, never typed in and never through stats.py: exact binomial and trinomial enumeration
(sign test, McNemar), the Wilson limits from the quadratic formula, numerical integration (TOST, Gelman-Carlin type S
and M), and, for the Wilcoxon signed-rank test, a critical value from all 2^n sign patterns plus an independent
simulation (random.Random(20261204), its own ranking). Without --write it prints the table; --write rewrites
power_reference.json beside this file. Standard library only.
"""
import json
import math
import random
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / "power_reference.json"
REF_SEED = 20261204  # differs from the package seed 20261203, so the two simulations are independent
REF_REPS = 10000


def norm_cdf(x):
    return 0.5 * (1.0 + math.erf(x / math.sqrt(2.0)))


def norm_pdf(x):
    return math.exp(-0.5 * x * x) / math.sqrt(2.0 * math.pi)


def z_quantile(p):
    lo, hi = -40.0, 40.0
    for _ in range(200):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if norm_cdf(mid) < p else (lo, mid)
    return (lo + hi) / 2


def simpson(f, a, b, steps=20000):
    h = (b - a) / steps
    s = f(a) + f(b)
    for i in range(1, steps):
        s += (4 if i % 2 else 2) * f(a + i * h)
    return s * h / 3


def binom_upper(n, k):
    """P(X >= k), X ~ Bin(n, 1/2)."""
    return sum(math.comb(n, i) for i in range(k, n + 1)) / 2 ** n


def sign_power(n, effect, alpha):
    """Exact: reject when the number of positive differences k has P(X >= k | 1/2) <= alpha; k ~ Bin(n, Phi(effect))."""
    q = norm_cdf(effect)
    return sum(math.comb(n, k) * q ** k * (1 - q) ** (n - k) for k in range(n + 1) if binom_upper(n, k) <= alpha)


def mcnemar_power(n, p_b, p_c, alpha):
    """Exact over the trinomial (b, c, concordant); one-sided exact binomial on the discordant pairs."""
    total = 0.0
    p0 = 1 - p_b - p_c
    for b in range(n + 1):
        for c in range(n - b + 1):
            d = b + c
            p = (sum(math.comb(d, i) for i in range(b, d + 1)) / 2 ** d) if d else 1.0
            if p <= alpha:
                total += math.factorial(n) / (math.factorial(b) * math.factorial(c) * math.factorial(n - d)) * \
                    p_b ** b * p_c ** c * p0 ** (n - d)
    return total


def wilson_halfwidth(n, p, z=1.959963984540054):
    # roots of (p - x)^2 n = z^2 x (1 - x)
    a = n + z * z
    b = -(2 * n * p + z * z)
    c = n * p * p
    disc = math.sqrt(b * b - 4 * a * c)
    return ((-b + disc) - (-b - disc)) / (2 * a) / 2


def tost_power(n, margin, effect, alpha):
    se = 1.0 / math.sqrt(n)
    z = z_quantile(1 - alpha)
    lo, hi = -margin + z * se, margin - z * se
    if hi <= lo:
        return 0.0
    return simpson(lambda x: norm_pdf((x - effect) / se) / se, lo, hi)


def retrodesign(d, se, alpha):
    z = z_quantile(1 - alpha / 2)
    dens = lambda x: norm_pdf((x - d) / se) / se
    far = d + 12 * se + z * se
    up = simpson(dens, z * se, far)
    down = simpson(dens, -far, -z * se)
    e_abs = simpson(lambda x: x * dens(x), z * se, far) + simpson(lambda x: -x * dens(x), -far, -z * se)
    power = up + down
    return {"power": power, "type_s": down / power, "type_m": e_abs / power / d}


def wilcoxon_critical(n, alpha):
    """Smallest W+ with P(W+ >= w) <= alpha, from all 2^n sign patterns of ranks 1..n."""
    counts = [0] * (n * (n + 1) // 2 + 1)
    for mask in range(2 ** n):
        counts[sum(r + 1 for r in range(n) if mask >> r & 1)] += 1
    tail = 0
    for w in range(len(counts) - 1, -1, -1):
        tail += counts[w]
        if tail / 2 ** n > alpha:
            return w + 1
    return 0


def wilcoxon_power_sim(n, effect, alpha):
    crit = wilcoxon_critical(n, alpha)
    rng = random.Random(REF_SEED)
    hits = 0
    for _ in range(REF_REPS):
        d = [rng.gauss(effect, 1.0) for _ in range(n)]
        order = sorted(range(n), key=lambda i: abs(d[i]))
        hits += sum(rank + 1 for rank, i in enumerate(order) if d[i] > 0) >= crit
    p = hits / REF_REPS
    return {"power": p, "mc_se": math.sqrt(p * (1 - p) / REF_REPS), "critical": crit}


def table():
    cases = []
    for n, eff in ((10, 0.0), (10, 0.8), (12, 0.6), (16, 0.55)):
        r = wilcoxon_power_sim(n, eff, 0.05)
        cases.append({"kind": "wilcoxon", "n": n, "effect": eff, "alpha": 0.05, "power": r["power"],
                      "mc_se": r["mc_se"], "critical": r["critical"], "source": "2^n enumeration + independent simulation"})
    for n, eff in ((10, 0.5), (24, 0.55), (40, 0.3)):
        cases.append({"kind": "sign", "n": n, "effect": eff, "alpha": 0.05, "power": sign_power(n, eff, 0.05),
                      "source": "exact binomial enumeration"})
    for n, pb, pc in ((30, 0.3, 0.1), (60, 0.2, 0.1), (20, 0.1, 0.1)):
        cases.append({"kind": "mcnemar", "n": n, "p_b": pb, "p_c": pc, "alpha": 0.05,
                      "power": mcnemar_power(n, pb, pc, 0.05), "source": "exact trinomial enumeration"})
    for n, p in ((50, 0.5), (600, 0.05), (263, 81 / 263)):
        cases.append({"kind": "wilson_halfwidth", "n": n, "p": p, "value": wilson_halfwidth(n, p),
                      "source": "quadratic formula"})
    for n, m, eff in ((24, 0.5, 0.0), (40, 0.5, 0.1), (100, 0.3, 0.0)):
        cases.append({"kind": "tost", "n": n, "margin": m, "effect": eff, "alpha": 0.05,
                      "power": tost_power(n, m, eff, 0.05), "source": "Simpson integration"})
    for d, se in ((0.1, 0.1), (0.5, 0.25), (2.0, 8.1)):
        r = retrodesign(d, se, 0.05)
        cases.append({"kind": "retrodesign", "true_effect": d, "se": se, "alpha": 0.05, **r,
                      "source": "Simpson integration"})
    # Published: Newcombe 1998 Table I, 81/263 -> 0.2553-0.3662 (the half-width of that interval).
    cases.append({"kind": "wilson_halfwidth", "n": 263, "p": 81 / 263, "value": (0.3662 - 0.2553) / 2,
                  "tolerance": 0.0001, "source": "Newcombe 1998, doi:10.1002/(SICI)1097-0258(19980430)17:8<857::AID-SIM777>3.0.CO;2-E, Table I"})
    return {"schema": "midigenesis.r6.power_reference.v1", "seed": REF_SEED, "reps": REF_REPS, "cases": cases}


def main(argv):
    t = table()
    text = json.dumps(t, indent=2, sort_keys=True) + "\n"
    if "--write" in argv:
        OUT.write_bytes(text.encode("utf-8"))
        print(f"wrote {OUT.name}: {len(t['cases'])} cases")
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
