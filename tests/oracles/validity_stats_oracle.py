#!/usr/bin/env python3
"""MG-287 independent oracle for the validity statistics (standard library only, run with `python -I`).

  validity_stats_oracle.py VALIDITY_TOOL [--program NAME]

Recomputes Spearman rho (Pearson correlation of mid-ranks), Kendall tau-b (explicit pair counting with tie
correction) and Krippendorff alpha (interval and ordinal, by enumerating every ordered pair of values inside each unit)
for constructed test data (not ratings, not human data) and compares them with `validity_tool stats`. Prints
"<k> cases, <m> mismatches"; exit 1 on any mismatch.
"""
import json
import math
import random
import subprocess
import sys


def midranks(v):
    order = sorted(range(len(v)), key=lambda i: v[i])
    r = [0.0] * len(v)
    i = 0
    while i < len(order):
        j = i
        while j + 1 < len(order) and v[order[j + 1]] == v[order[i]]:
            j += 1
        for k in range(i, j + 1):
            r[order[k]] = (i + j + 2) / 2.0
        i = j + 1
    return r


def pearson(a, b):
    n = len(a)
    ma, mb = sum(a) / n, sum(b) / n
    sab = sum((x - ma) * (y - mb) for x, y in zip(a, b))
    saa = sum((x - ma) ** 2 for x in a)
    sbb = sum((y - mb) ** 2 for y in b)
    if saa == 0 or sbb == 0:
        return None
    return sab / math.sqrt(saa * sbb)


def spearman(x, y):
    if len(x) < 3 or len(x) != len(y):
        return None
    return pearson(midranks(x), midranks(y))


def kendall_tau_b(x, y):
    n = len(x)
    if n < 3 or n != len(y):
        return None
    c = d = tx = ty = 0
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
                c += 1
            else:
                d += 1
    denom = math.sqrt((c + d + tx) * (c + d + ty))
    return None if denom == 0 else (c - d) / denom


def alpha(matrix, level):
    units = []
    for u in range(len(matrix[0])):
        vals = [row[u] for row in matrix if row[u] is not None]
        if len(vals) >= 2:
            units.append(vals)
    if len(units) < 2:
        return None
    allv = [v for vals in units for v in vals]
    n = len(allv)
    cats = sorted(set(allv))
    freq = {c: allv.count(c) for c in cats}

    def delta2(a, b):
        if level == "interval":
            return (a - b) ** 2
        lo, hi = min(a, b), max(a, b)
        s = sum(freq[g] for g in cats if lo <= g <= hi) - (freq[a] + freq[b]) / 2.0
        return s * s

    do = 0.0
    for vals in units:
        m = len(vals)
        for i in range(m):
            for j in range(m):
                if i != j:
                    do += delta2(vals[i], vals[j]) / (m - 1)
    de = 0.0
    for a in allv:
        for b in allv:
            de += delta2(a, b)
    # sum over all ordered pairs of pairable values = sum_c sum_k n_c n_k delta^2 (self pairs have delta 0)
    if de == 0:
        return None
    return 1.0 - (n - 1) * do / de


def run(tool, *args):
    return json.loads(subprocess.run([*tool, *args], capture_output=True, text=True, check=True).stdout)


def close(a, b):
    if a is None or b is None:
        return a is None and b is None
    return abs(a - b) < 1e-9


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
    corr = [([1, 2, 3, 4, 5], [2, 1, 4, 3, 5]), ([1, 2, 2, 3], [1, 2, 3, 4]), ([1, 1, 1], [1, 2, 3]), ([1, 2], [2, 1])]
    for _ in range(40):
        n = rng.randint(3, 25)
        corr.append(([rng.randint(0, 6) for _ in range(n)], [rng.randint(1, 7) for _ in range(n)]))
    for x, y in corr:
        cases += 1
        got = run(tool, "stats", "corr", ",".join(map(str, x)), ",".join(map(str, y)))
        if not (close(got["rho"], spearman(x, y)) and close(got["tau_b"], kendall_tau_b(x, y))):
            mismatches += 1
            print(f"MISMATCH corr {x} {y}: tool {got} oracle {spearman(x, y)} {kendall_tau_b(x, y)}")
    mats = [[[1, 2, 3, 4], [1, 2, 3, 4]], [[1, 7, 1, 7], [7, 1, 7, 1]], [[1, None, 3], [2, 5, None], [1, 4, 3]]]
    for _ in range(30):
        r, u = rng.randint(2, 5), rng.randint(2, 15)
        mats.append([[None if rng.random() < 0.15 else rng.randint(1, 7) for _ in range(u)] for _ in range(r)])
    for m in mats:
        arg = ";".join(",".join("na" if v is None else str(v) for v in row) for row in m)
        for level in ("interval", "ordinal"):
            cases += 1
            got = run(tool, "stats", "alpha", level, arg)["alpha"]
            exp = alpha(m, level)
            if not close(got, exp):
                mismatches += 1
                print(f"MISMATCH alpha {level} {m}: tool {got} oracle {exp}")
    print(f"{cases} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())
