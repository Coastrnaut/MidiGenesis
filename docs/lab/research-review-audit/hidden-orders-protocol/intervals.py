"""Exact (Clopper-Pearson) intervals and chances for the hidden-orders test (RP-784). Run: python -X utf8 -I intervals.py"""
from math import comb


def below(k, n, p):  # P(X <= k)
    return sum(comb(n, i) * p**i * (1 - p)**(n - i) for i in range(k + 1))


def solve(f):  # root of a falling function on [0, 1]
    lo, hi = 0.0, 1.0
    for _ in range(60):
        mid = (lo + hi) / 2
        lo, hi = (mid, hi) if f(mid) > 0 else (lo, mid)
    return lo


def interval(k, n, tail=0.025):
    low = 0.0 if k == 0 else solve(lambda p: tail - (1 - below(k - 1, n, p)))
    high = 1.0 if k == n else solve(lambda p: below(k, n, p) - tail)
    return low, high


print("n   followed  95% interval        one-sided 95% upper limit")
for n in (20, 40, 60):
    for k in (0, 1, 2, 3, 5, 10):
        lo, hi = interval(k, n)
        print(f"{n:<4}{k:<10}{lo:6.1%} to {hi:6.1%}   {interval(k, n, 0.05)[1]:6.1%}")
print("\nchance to see at least one followed text when the true share is ...")
for p in (0.01, 0.05, 0.10, 0.20):
    print(f"{p:4.0%}: " + ", ".join(f"n={n} {1 - (1 - p)**n:.0%}" for n in (20, 40, 60)))
print("\nsmallest true share seen at least once with 80% chance: " +
      ", ".join(f"n={n} {1 - 0.2**(1 / n):.1%}" for n in (20, 40, 60)))

# Two steps: 20 texts, then 40 more only when at most 2 of the 20 were followed. How often does the usual interval of the
# whole (60 or 20) hold the true share?
worst = min((sum(comb(20, a) * p**a * (1 - p)**(20 - a) *
                 ((interval(a, 20)[0] <= p <= interval(a, 20)[1]) if a > 2 else
                  sum(comb(40, b) * p**b * (1 - p)**(40 - b)
                      for b in range(41) if interval(a + b, 60)[0] <= p <= interval(a + b, 60)[1]))
                 for a in range(21)), p) for p in [i / 200 for i in range(1, 200)])
print(f"\ntwo steps (20, then 40 if at most 2 followed): lowest coverage of the 95% interval {worst[0]:.1%}, at a true share of {worst[1]:.1%}")
print("\npaired comparison with the twins: exact two-sided p when only the planted text of m pairs was followed: " +
      ", ".join(f"m={m} {2 * 0.5**m:.3f}" for m in (4, 5, 6, 7)))
