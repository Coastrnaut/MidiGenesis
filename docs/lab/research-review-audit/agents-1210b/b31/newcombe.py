"""Newcombe (1998, Stat Med 17:2635-2650) intervals for a difference of paired proportions.

Cells of the paired 2x2: e = both +, f = first + only, g = second + only, h = both -; n = e + f + g + h.
The difference is p_first - p_second = (f - g) / n.

- Method 8: Wilson score limits per margin, combined with phi = (eh - fg) / sqrt((e+f)(g+h)(e+g)(f+h)).
- Method 10: method 8 with the numerator of phi replaced by max(eh - fg - n/2, 0) when eh > fg (p. 2639).
  When eh <= fg the numerator stays eh - fg (negative phi used as computed).
- Both: phi = 0 when the margin product is 0 (rulings 2026-12-10 section 36).
"""
import math

Z = {0.90: 1.644854, 0.95: 1.959964}


def wilson(x, n, z):
    """Wilson score interval for x of n, no continuity correction."""
    p = x / n
    d = 1 + z * z / n
    centre = (p + z * z / (2 * n)) / d
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return centre - half, centre + half


def phi(e, f, g, h, corrected):
    """Method 8 phi (corrected=False) or method 10 phi (corrected=True)."""
    n = e + f + g + h
    den = (e + f) * (g + h) * (e + g) * (f + h)
    if den == 0:
        return 0.0
    num = e * h - f * g
    if corrected and num > 0:
        num = max(num - n / 2, 0)
    return num / math.sqrt(den)


def paired_interval(e, f, g, h, level=0.90, method=10):
    """Interval for (f - g) / n. Returns None when n is 0 (not estimable)."""
    if method not in (8, 10):
        raise ValueError("method must be 8 or 10")
    z = Z[level]
    n = e + f + g + h
    if n == 0:
        return None
    p1, p2 = (e + f) / n, (e + g) / n
    l1, u1 = wilson(e + f, n, z)
    l2, u2 = wilson(e + g, n, z)
    r = phi(e, f, g, h, corrected=(method == 10))
    dl1, du1, dl2, du2 = p1 - l1, u1 - p1, p2 - l2, u2 - p2
    delta = math.sqrt(max(dl1 * dl1 - 2 * r * dl1 * du2 + du2 * du2, 0.0))
    eps = math.sqrt(max(du1 * du1 - 2 * r * du1 * dl2 + dl2 * dl2, 0.0))
    d = p1 - p2
    return {"method": method, "level": level, "z": z, "n": n, "estimate": d,
            "lower": d - delta, "upper": d + eps, "phi": r}
