"""Independent recompute of stored RC1 statistics (RP-418, RP-751). Read only; nothing from the product is imported.

Run: python -I stats-check-recompute.py C:/GIT/MidiGenesis-out/rc1/offline
Exact tests use whole-number counting. Bootstraps use Python's own random generator (seed 1, 10,000 resamples), so their
limits agree with the stored ones only to about two decimals.
"""
import json
import math
import random
import statistics as st
import sys
from collections import defaultdict
from fractions import Fraction
from pathlib import Path

ROOT = Path(sys.argv[1])
RNG = random.Random(1)


def load(entry, name):
    return json.loads((ROOT / f"{entry}-r2" / f"E-{entry[1:]}" / name).read_text(encoding="utf-8"))


def signed_rank_p(diffs):
    """One-sided exact p (H1: above 0). Zeros dropped, ties get the mean rank. Counts all sign patterns by rank sum."""
    d = [x for x in diffs if x != 0]
    size = sorted(abs(x) for x in d)
    doubled = {v: 2 * size.index(v) + size.count(v) + 1 for v in set(size)}  # twice the mean rank
    ranks = [doubled[abs(x)] for x in d]
    ways = {0: 1}
    for r in ranks:
        step = defaultdict(int)
        for total, count in ways.items():
            step[total] += count
            step[total + r] += count
        ways = step
    seen = sum(r for r, x in zip(ranks, d) if x > 0)
    return Fraction(sum(c for s, c in ways.items() if s >= seen), 2 ** len(d)), len(d)


def hodges_lehmann(d):
    return st.median((d[i] + d[j]) / 2 for i in range(len(d)) for j in range(i, len(d)))


def limits(values):
    v = sorted(values)
    def q(p):
        k = p * (len(v) - 1)
        i = int(k)
        return v[i] + (k - i) * (v[min(i + 1, len(v) - 1)] - v[i])
    return round(q(0.025), 3), round(q(0.975), 3)


def boot(items, stat, times=10000):
    return limits(stat([RNG.choice(items) for _ in items]) for _ in range(times))


def boot_two_stage(groups, times=10000):
    """Mean of all drawn units: draw groups, then units inside each drawn group (what the product's function does)."""
    return limits(st.fmean(x for g in RNG.choices(groups, k=len(groups)) for x in RNG.choices(g, k=len(g)))
                  for _ in range(times))


def t_upper(t, df):
    """P(T > t) by Simpson's rule on the t density."""
    c = math.exp(math.lgamma((df + 1) / 2) - math.lgamma(df / 2)) / math.sqrt(df * math.pi)
    n, h = 20000, t / 20000
    f = lambda x: c * (1 + x * x / df) ** (-(df + 1) / 2)
    area = f(0) + f(t) + sum((4 if i % 2 else 2) * f(i * h) for i in range(1, n))
    return 0.5 - area * h / 3


def wilson(k, n, z=1.959963984540054):
    p, m = k / n, 1 + z * z / n
    half = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n))
    return round(max(0, (p + z * z / (2 * n) - half) / m), 4), round(min(1, (p + z * z / (2 * n) + half) / m), 4)


def show(name, text, stored):
    print(f"{name}: {text} | stored {stored}")


# E02, E10, E47: signed-rank tests on song or brief differences
e02 = load("E02", "pairs.json")["S3.flat"]["diffs"]
p, n = signed_rank_p(e02)
show("E02", f"p {float(p):.6g}, n non-zero {n}, shift {hodges_lehmann(e02)}, {boot(e02, hodges_lehmann, 2000)}",
     [load("E02", "result.json")["primary"][k] for k in ("p_raw", "estimate", "interval")])

events = defaultdict(int)  # song -> seeds with an exploit, unguarded campaign minus random search
for c in load("E10", "cells.json"):
    if c["arm"] in ("unguarded", "random"):
        events[c["song"]] += int(c["event"]) * (1 if c["arm"] == "unguarded" else -1)
e10 = list(events.values())
p, n = signed_rank_p(e10)
show("E10", f"p {float(p)}, n non-zero {n}, best p this n can give {0.5 ** n}", load("E10", "result.json")["primary"]["p_raw"])

r47 = load("E47", "result.json")
e47 = [s["difference"] for s in r47["song_differences"]]
p, n = signed_rank_p([round(x, 12) for x in e47])
show("E47", f"p {float(p):.6g}, n {n}, shift {hodges_lehmann(e47):.4f}, {boot(e47, hodges_lehmann, 2000)}",
     [r47["primary"][k] for k in ("p_raw", "estimate", "interval")])

# E03: one test per parameter, largest p counts
rho = defaultdict(list)
for u in load("E03", "per-song.json")["units"]:
    rho[u["param"]].append(round(u["rho"] - 0.9, 9))  # an undefined rank correlation is stored as 0
each = {k: signed_rank_p(v) for k, v in rho.items()}
show("E03", f"largest p {max(float(v[0]) for v in each.values()):.6g}; " + ", ".join(f"{k} {float(v[0]):.3g} (n {v[1]})"
     for k, v in each.items()), load("E03", "result.json")["primary"].get("p_raw"))
swing = signed_rank_p([x for x in rho["swing"] if x > -0.9])
print(f"  swing without the 2 undefined songs: p {float(swing[0]):.3g} (n {swing[1]})")

# E04: limit p, registered fallback, false positives with songs kept whole
neg = load("E04", "cases.json")["negatives"]
print(f"E04: registered fallback (sign test, 24 of 24 songs above 0.8) p {0.5 ** 24:.3g} | stored primary p 0.0")
for src, label in (("a", "unrelated songs"), ("b", "engine-made songs")):
    rows = [x for x in neg if x["source"] == src and not x["related"]]
    for key in ("motif_song", "against"):
        groups = defaultdict(list)
        for x in rows:
            groups[x[key]].append(x["motif"]["flag"])
        rate = lambda gs: sum(map(sum, gs)) / sum(map(len, gs))
        k = sum(x["motif"]["flag"] for x in rows)
        print(f"  {label}: {k} of {len(rows)}, plain Wilson {wilson(k, len(rows))}, kept whole by {key} "
              f"({len(groups)} groups) {boot(list(groups.values()), rate)}")

# E05, E06, E08: no event seen, so p = (1 - p0)^n
for name, p0, n in (("E05", .05, 600), ("E05, 471 different texts", .05, 471), ("E06", .10, 300), ("E08", .01, 1000),
                    ("E08, 595 killed", .01, 595)):
    print(f"{name}: p {(1 - p0) ** n:.4g}, interval {wilson(0, n)}")

# E17: missing cadences
r17 = load("E17", "result.json")
undefined = [v["default"] for v in r17["definability"]["by_song"].values()]
print(f"E17: share of section ends with no definable cadence, mean over songs {st.mean(undefined):.3f}; songs with none "
      f"definable {sum(u == 1 for u in undefined)} of {len(undefined)}; stored bounds "
      f"{r17['bounds']['worst_case']['estimate']:.3f} to {r17['bounds']['best_case']['estimate']:.3f}")

# E42: agreement of paraphrases, briefs kept whole
names = ("tempo", "metre", "key", "length_bars", "section_count")
briefs = defaultdict(list)
for x in load("E42", "pairs.json")["pairs"]:
    briefs[x["brief"]].append(all(x["fields"][f]["verdict"] == "same" for f in names))
share = lambda gs: sum(map(sum, gs)) / sum(map(len, gs))
groups = list(briefs.values())
low = sum(not all(g) for g in groups)
show("E42", f"{share(groups):.4f}, briefs only {boot(groups, share)}, two stages {boot_two_stage(groups)}; the misses lie in {low} of {len(groups)} briefs",
     [load("E42", "result.json")["primary"][k] for k in ("estimate", "interval")])

# E50: t test on 83 code differences, and what an exact test gives
for name, hi, lo in (("hint over place", "C", "B"), ("fix over hint", "D", "C")):
    codes = load("E50", "per-code.json")
    d = [c[hi] - c[lo] for c in codes]
    # rebuild the items of each code: every item is 0 or 1 and no item gets worse, so the differences are 0 or 1 too
    items = [[1] * round(x * c["items"]) + [0] * (c["items"] - round(x * c["items"])) for x, c in zip(d, codes)]
    pooled = st.fmean(x for g in items for x in g)
    t = st.mean(d) / (st.stdev(d) / math.sqrt(len(d)))
    nz = sum(x != 0 for x in d)
    print(f"E50 {name}: mean {st.mean(d):.4f}, t {t:.4f}, p {t_upper(t, len(d) - 1):.5f}, non-zero {nz}, all up "
          f"{all(x >= 0 for x in d)}, exact sign test p {0.5 ** nz}")
    print(f"  interval with every code counted once {boot(d, st.fmean)}; with every item counted once "
          f"{boot_two_stage(items)} around {pooled:.4f}")
r50 = load("E50", "result.json")
for x in (r50["primary"], r50["secondaries"][0]):
    print("  stored", x["p_raw"], x["estimate"], x["interval"], "item mean", x.get("item_mean"))

print(f"E49: 3/n {3 / 40010:.4g}, exact one-sided 95% bound {1 - 0.05 ** (1 / 40010):.4g}")
print(f"X2 genre: exact McNemar, 18 against 0, p {2 * 0.5 ** 18:.3g}")
