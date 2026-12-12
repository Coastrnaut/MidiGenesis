"""RP-310: Newcombe (1998) paired method 10, written from the definition on p. 2639. Nothing from the product is imported.

Newcombe RG. Improved confidence intervals for the difference between binomial proportions based on paired data.
Stat Med 1998;17:2635-2650. Definition p. 2639, printed limits Table III pp. 2641-2642 (95%).

The limits below were read from the paper by research on 2026-12-10 (agents-1210b/b11-newcombe-method10-check.md).
The paper itself is not stored in the project, so the copying of the table was not checked a second time.

Route: the Wilson limits are found as the two values of P where |p - P| = z * sqrt(P(1-P)/n) (bisection, 50 digits),
not with the closed formula the product uses. Run: python -I stats-check-method10.py [effects_reference.json]
The optional file is the product's committed list of expected values; it is only compared, never used.
"""
import json
import sys
from decimal import Decimal as D, getcontext

getcontext().prec = 50
Z95 = D("1.959963984540054")

# e both +, f first only, g second only, h neither; printed method 10 lower and upper limit
TABLE3 = [
    (36, 12, 2, 0, "0.0569", "0.3404"), (20, 12, 2, 16, "0.0562", "0.3292"), (18, 12, 2, 18, "0.0562", "0.3290"),
    (36, 14, 0, 0, "0.1528", "0.4167"), (35, 14, 0, 1, "0.1461", "0.4175"), (18, 14, 0, 18, "0.1441", "0.3963"),
    (2, 97, 1, 0, "0.8721", "0.9854"), (1, 97, 1, 1, "0.8736", "0.9850"), (0, 29, 1, 0, "0.6666", "0.9882"),
    (2, 98, 0, 0, "0.9178", "0.9945"), (1, 98, 0, 1, "0.9171", "0.9916"), (0, 30, 0, 0, "0.8395", "1.0"),
    (54, 0, 0, 0, "-0.0664", "0.0664"), (53, 0, 0, 1, "-0.0729", "0.0729"), (30, 0, 0, 24, "-0.0358", "0.0358"),
    (29, 0, 0, 25, "-0.0354", "0.0354"), (28, 0, 0, 26, "-0.0352", "0.0352"), (27, 0, 0, 27, "-0.0351", "0.0351")]


def score_limit(x, n, z, upper):
    """Root of (p - P)^2 = z^2 P(1-P)/n above (or below) p."""
    p = D(x) / n
    if (upper and x == n) or (not upper and x == 0):
        return p
    inside, outside = p, D(1) if upper else D(0)
    for _ in range(160):
        mid = (inside + outside) / 2
        if (p - mid) ** 2 <= z * z * mid * (1 - mid) / n:
            inside = mid
        else:
            outside = mid
    return inside


def method10(e, f, g, h, z=Z95, corrected=True):
    n = e + f + g + h
    row1, row2 = e + f, e + g
    p1, p2 = D(row1) / n, D(row2) / n
    below1, above1 = p1 - score_limit(row1, n, z, False), score_limit(row1, n, z, True) - p1
    below2, above2 = p2 - score_limit(row2, n, z, False), score_limit(row2, n, z, True) - p2
    margins = D(row1) * (n - row1) * row2 * (n - row2)
    top = D(e * h - f * g)
    if corrected and top > 0:
        top = max(top - D(n) / 2, D(0))
    phi = top / margins.sqrt() if margins else D(0)
    low = below1 ** 2 - 2 * phi * below1 * above2 + above2 ** 2
    high = above1 ** 2 - 2 * phi * above1 * below2 + below2 ** 2
    diff = D(f - g) / n
    return diff - max(low, D(0)).sqrt(), diff + max(high, D(0)).sqrt()


def main():
    limits_ok = rows_ok = plain_ok = 0
    for e, f, g, h, lo, hi in TABLE3:
        got, plain = method10(e, f, g, h), method10(e, f, g, h, corrected=False)
        near = [abs(a - D(b)) <= D("0.00005") for a, b in zip(got, (lo, hi))]
        limits_ok += sum(near)
        rows_ok += all(near)
        plain_ok += all(abs(a - D(b)) <= D("0.00005") for a, b in zip(plain, (lo, hi)))
        print(f"{e},{f},{g},{h}: printed {lo}, {hi}; computed {got[0]:.6f}, {got[1]:.6f}; {'ok' if all(near) else 'DIFFERS'}")
    print(f"method 10: {rows_ok} of 18 rows, {limits_ok} of 36 limits within 0.00005")
    print(f"without the correction (method 8) only {plain_ok} of 18 method 10 rows fit")
    for name, cells in (("X2 tempo, key, metre", (24, 0, 0, 0)), ("X2 genre", (6, 18, 0, 0))):
        print(f"{name} {cells}: {method10(*cells)[0]:.4f}, {method10(*cells)[1]:.4f}")
    if len(sys.argv) > 1:
        ref = json.load(open(sys.argv[1], encoding="utf-8"))["newcombe_paired"]
        worst = D(0)
        for case in ref["exact"]:
            z = Z95 if case["level"] == 0.95 else D("1.644853626951472")
            for a, b in zip(method10(*case["table"], z=z), case["m10"]):
                worst = max(worst, abs(a - D(b)))
        print(f"product expected values: {len(ref['exact'])} tables, largest difference {worst:.1e}")
        same = sum([D(str(x)) if x is not None else None for x in c["m10"]] == [D(lo), D(hi)]
                   for c, (*_, lo, hi) in zip(ref["table3"], TABLE3))
        print(f"product copy of Table III: {same} of 18 method 10 rows the same (it leaves one printed limit empty)")


if __name__ == "__main__":
    main()
