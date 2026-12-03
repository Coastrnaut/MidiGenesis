#!/usr/bin/env python3
"""MG-274 independent dominance oracle (stdlib only, never touches the network).

Runs `metric_tool rank-synthetic`, then for each unknown policy recomputes Pareto dominance by brute force from the
printed common-scale objective values (null = unknown) and the non-dominated fronts by definition:
front 0 = candidates no candidate dominates; front k+1 = candidates dominated only by candidates in fronts <= k.
Also checks dominated-by counts. Prints "<n> candidates x <p> policies, 0 mismatches" on success.
Usage: python -I ranking_oracle.py <metric_tool> [--program NAME]
"""
import json
import subprocess
import sys


def dominates(a, b, policy):
    strict = False
    for x, y in zip(a, b):
        if (x is None or y is None) and policy == "incomparable":
            return False
        x = -1.0 if x is None else x
        y = -1.0 if y is None else y
        if x < y:
            return False
        if x > y:
            strict = True
    return strict


def fronts_by_definition(vals, policy):
    n = len(vals)
    remaining = set(range(n))
    fronts = []
    while remaining:
        f = sorted(i for i in remaining if not any(dominates(vals[j], vals[i], policy) for j in remaining if j != i))
        fronts.append(f)
        remaining -= set(f)
    return fronts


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
    out = subprocess.run([sys.argv[1], *program, "rank-synthetic"], capture_output=True, text=True, check=True).stdout
    rep = json.loads(out)
    bad = []
    n = 0
    for p in rep["policies"]:
        policy = p["policy"]
        cands = p["candidates"]
        n = len(cands)
        vals = [c["values"] for c in cands]
        exp = fronts_by_definition(vals, policy)
        if exp != p["fronts"]:
            bad.append(f"{policy}: fronts differ ({len(exp)} expected, {len(p['fronts'])} reported)")
        for k, f in enumerate(exp):
            for i in f:
                if cands[i]["front"] != k:
                    bad.append(f"{policy}: {cands[i]['id']} front {cands[i]['front']} != {k}")
        for i, c in enumerate(cands):
            by = sum(1 for j in range(n) if j != i and dominates(vals[j], vals[i], policy))
            if c["dominated_by"] != by:
                bad.append(f"{policy}: {c['id']} dominated_by {c['dominated_by']} != {by}")
    for b in bad[:20]:
        print("MISMATCH", b)
    print(f"{n} candidates x {len(rep['policies'])} policies, {len(bad)} mismatches")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
