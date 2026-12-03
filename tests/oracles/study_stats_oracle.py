#!/usr/bin/env python3
"""MG-285 independent oracle for the paired statistics (standard library only, run with `python -I`).

  study_stats_oracle.py STUDY_TOOL [--program NAME]

Recomputes the Wilcoxon signed-rank statistics, the exact two-sided p-value (by brute-force enumeration of all 2^n
sign assignments of the mid-ranks, exact rational arithmetic), the rank-biserial correlation and Holm step-down
decisions for constructed test datasets (integer differences with zeros and ties; not ratings, not human data), and
compares them with `study_tool signed-rank` / `study_tool holm`. Prints "<k> cases, <m> mismatches"; exit 1 on any
mismatch.
"""
import itertools
import json
import random
import subprocess
import sys
from fractions import Fraction


def midranks(values):
    order = sorted(range(len(values)), key=lambda i: values[i])
    ranks = [Fraction(0)] * len(values)
    i = 0
    while i < len(order):
        j = i
        while j + 1 < len(order) and values[order[j + 1]] == values[order[i]]:
            j += 1
        r = Fraction(i + 1 + j + 1, 2)
        for k in range(i, j + 1):
            ranks[order[k]] = r
        i = j + 1
    return ranks


def signed_rank(diffs):
    nz = [d for d in diffs if d != 0]
    n = len(nz)
    if n == 0:
        return {"n": 0, "zeros": len(diffs), "w_plus": 0.0, "w_minus": 0.0, "p": 1.0, "r": 0.0}
    ranks = midranks([abs(d) for d in nz])
    wp = sum(r for r, d in zip(ranks, nz) if d > 0)
    wm = sum(r for r, d in zip(ranks, nz) if d < 0)
    le = ge = 0
    for signs in itertools.product((0, 1), repeat=n):
        w = sum(r for r, s in zip(ranks, signs) if s)
        le += w <= wp
        ge += w >= wp
    total = 2 ** n
    p = min(Fraction(1), 2 * min(Fraction(le, total), Fraction(ge, total)))
    return {"n": n, "zeros": len(diffs) - n, "w_plus": float(wp), "w_minus": float(wm), "p": float(p),
            "r": float((wp - wm) / (wp + wm))}


def holm(ps, alpha):
    m = len(ps)
    vals = [1.0 if p is None else p for p in ps]
    order = sorted(range(m), key=lambda i: (vals[i], i))
    adjusted = [1.0] * m
    rejected = [False] * m
    running = 0.0
    stop = False
    for step, i in enumerate(order):
        running = max(running, min(1.0, (m - step) * vals[i]))
        adjusted[i] = running
        if not stop and ps[i] is not None and vals[i] <= alpha / (m - step):
            rejected[i] = True
        else:
            stop = True
    return adjusted, rejected


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main():
    program = take_program(sys.argv)
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    tool = [sys.argv[1], *program]
    rng = random.Random(20261130)
    cases = mismatches = 0
    datasets = [[1, 2, 3, 4, 5, 6], [1, -2, 3, 4, 5, 6], [1, 1, -1, 2], [0, 0, 0], [0, 1, -1, 0, 2, -2, 3]]
    for _ in range(60):
        n = rng.randint(1, 13)
        datasets.append([rng.randint(-3, 4) for _ in range(n)])
    for d in datasets:
        cases += 1
        out = subprocess.run([*tool, "signed-rank", *[str(x) for x in d]], capture_output=True, text=True, check=True).stdout
        got = json.loads(out)
        exp = signed_rank(d)
        ok = got["n"] == exp["n"] and got["zeros"] == exp["zeros"] and got["w_plus"] == exp["w_plus"] \
            and got["w_minus"] == exp["w_minus"] and abs(got["p"] - exp["p"]) < 1e-9 and abs(got["r"] - exp["r"]) < 1e-9
        if not ok:
            mismatches += 1
            print(f"MISMATCH signed-rank {d}: tool {got} oracle {exp}")
    for _ in range(40):
        m = rng.randint(1, 12)
        ps = [None if rng.random() < 0.2 else round(rng.random() ** 3, 6) for _ in range(m)]
        cases += 1
        out = subprocess.run([*tool, "holm", "0.05", *["na" if p is None else repr(p) for p in ps]], capture_output=True, text=True,
                             check=True).stdout
        got = json.loads(out)
        adj, rej = holm(ps, 0.05)
        ok = all(abs(g["adjusted"] - a) < 1e-12 and g["rejected"] == r for g, a, r in zip(got, adj, rej)) and len(got) == m
        if not ok:
            mismatches += 1
            print(f"MISMATCH holm {ps}: tool {got} oracle {list(zip(adj, rej))}")
    print(f"{cases} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())
