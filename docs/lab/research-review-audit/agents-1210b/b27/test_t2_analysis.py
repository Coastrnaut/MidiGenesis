"""Tests for t2_analysis.py on the synthetic tree from make_fixtures.py (synthetic data only).

Usage:  python -I test_t2_analysis.py [--order <t2-order.txt>]   (default: ../../t2-order.txt)
"""
import importlib.util
import math
import os
import random
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


t2, fx = load("t2_analysis"), load("make_fixtures")
CHECKS = []


def check(name, cond):
    CHECKS.append((name, bool(cond)))
    print(("PASS " if cond else "FAIL ") + name)


def close(a, b):
    return a is not None and abs(a - b) < 1e-12


def independent_interval(values_by_block, key):
    """Re-implementation of T2-6 for the check: same generator, same draws, nearest rank."""
    rng = random.Random(20261209)
    means = []
    for _ in range(10000):
        pick = rng.choices(values_by_block, k=len(values_by_block))
        vals = [p[key] for p in pick if p[key] is not None]
        if vals:
            means.append(sum(vals) / len(vals))
    means.sort()
    return [means[math.ceil(0.05 * len(means)) - 1], means[math.ceil(0.95 * len(means)) - 1]]


def main():
    order = sys.argv[sys.argv.index("--order") + 1] if "--order" in sys.argv else os.path.join(HERE, "..", "..", "t2-order.txt")
    with tempfile.TemporaryDirectory() as tmp:
        root = os.path.join(tmp, "T2")
        fx.build(order, root)
        r = t2.analyse(root, order)
        rows = {x["pos"]: x for x in r["rows"]}

        # Planted answers, by hand (make_fixtures.py docstring).
        check("complete blocks = 20 (1-18, 21, 22)", r["complete_blocks"] == list(range(1, 19)) + [21, 22])
        check("incomplete blocks = 19, 20, 23, 24", r["incomplete_blocks"] == [19, 20, 23, 24])
        check("tokens estimand over 19 blocks (22 has an undefined f)", r["n_tokens_blocks"] == 19)
        check("tokens effect = (18 x 0.2 - 0.2) / 19", close(r["estimates"]["tokens"], 3.4 / 19))
        check("turns effect on h = (19 x 1 + 0.5) / 20", close(r["estimates"]["turns_h"], 19.5 / 20))
        appr = [1.5 + (b % 3) / 2 for b in list(range(1, 19)) + [21]] + [0.0]
        check("turns effect on approvals = planted mean", close(r["estimates"]["turns_approved"], sum(appr) / 20))
        check("sensitivity without reduced caps = (18 x 0.25 - 0.2) / 19",
              close(r["sensitivity_tokens_without_reduced_caps"], 4.3 / 19))
        cell = {tuple(c["cell"]): c for c in r["cells"]}
        check("(400,4): provider.max_tokens not counted, f = 0.4", close(cell[(400, 4)]["mean_f"], 0.4)
              and cell[(400, 4)]["by_code"]["response.tool_input"] == 20)
        check("(400,8): budget.tokens counted (A4)", cell[(400, 8)]["by_code"]["budget.tokens"] == 19)
        check("(1500,4): session clamp 377 counted (20 complete-block songs; all rows 23 x 377 + row 83's 700)",
              cell[(1500, 4)]["reduced_caps"] == 20 and cell[(1500, 4)]["reduced_cap_values_all"] == [377] * 23 + [700])
        check("(1500,4): literal requests 1024/800/600/400 below the cap not counted (section 41)",
              cell[(1500, 4)]["below_cap_full_session_values_seen"] == [400, 600, 800, 1024])
        check("(1500,8): literal 1024/800 requests and the 1000 plan call give 0 reduced caps",
              cell[(1500, 8)]["reduced_caps"] == 0 and cell[(1500, 8)]["reduced_cap_values_all"] == []
              and close(cell[(1500, 8)]["mean_f"], 0.1))
        check("full-session values: 400 cell {400, 600, 800, 1024, 8192}, 1500 cell adds 1500",
              cell[(400, 4)]["full_session_values"] == [400, 600, 800, 1024, 8192]
              and cell[(1500, 8)]["full_session_values"] == [400, 600, 800, 1024, 1500, 8192])
        check("role literals listed with source lines",
              [x["literal"] for x in r["role_literals"]] == [1024, 800, 600, 400, 400]
              and all(".cpp:" in x["source"] for x in r["role_literals"]))
        check("unit: 377 is never a full-session value; 1024 and 800 always are",
              all(377 not in t2.full_session_values(rc, 8192, 8192) and {1024, 800} <= t2.full_session_values(rc, 8192, 8192)
                  for rc in (400, 1500)))
        check("row 83: f capped at 1, sensitivity 2/2", close(rows[83]["song"]["f"], 1.0)
              and close(rows[83]["song"]["f_without_reduced"], 1.0))
        check("mean f at 1500 = (18 x 0.3 + 1.1) / 38", close(r["rules"]["mean_f_1500"]["value"], 6.5 / 38))
        check("completed 40 vs 39, tolerance floor(40/24) = 1", r["rules"]["completed_1500_vs_400"]["value"] == [40, 39, 1])
        usd400 = (20 * 1.00 + 19 * 1.20 + 0.05) / 40
        check("USD means 1.65 vs planted 400 mean", close(r["rules"]["usd_1500_vs_400"]["value"][0], 1.65)
              and close(r["rules"]["usd_1500_vs_400"]["value"][1], usd400))
        check("decision: tokens positive, turns positive, k* = 8",
              r["tokens_positive"] and r["turns_positive"] and r["k_star"] == 8)

        # Attempt-2 selection (G2, T2-7).
        check("rows 1-2 read from attempt 1", rows[1]["used"] == rows[1]["folder"] and rows[2]["used"] == rows[2]["folder"])
        check("rows 3-24 read from -a2", all(rows[p]["used"] == rows[p]["folder"] + "-a2" for p in range(3, 25)))
        check("decoy attempt-1 values never read", all(x["song"] is None or x["song"]["approved"] != 99 for x in r["rows"]))
        check("booked not billed = 23 x 0.191", close(sum(x["booked_not_billed_usd"] for x in r["rows"]), 23 * 0.191))

        # Incomplete-block exclusion (T2-2, G4).
        check("row 96 missing: no folder", rows[96]["missing"].startswith("no folder"))
        check("row 92 missing: only a 0-token refusal", rows[92]["missing"].startswith("no attempt reached"))
        check("row 80 missing: cap stop", rows[80]["missing"].startswith("cap stop"))
        check("row 76 missing: configuration mismatch", rows[76]["missing"].startswith("configuration"))
        check("no incomplete block in the contrasts", not {c["block"] for c in r["per_block"]} & {19, 20, 23, 24})

        # f undefined with 0 loops (T2-1).
        b22 = [c for c in r["per_block"] if c["block"] == 22][0]
        check("row 88: 0 loops, f undefined", rows[88]["song"]["f"] is None and rows[88]["song"]["loops"] == 0)
        check("block 22 out of tokens, in both turns estimands", b22["tokens"] is None and b22["turns_h"] is not None)

        # Bootstrap reproduced independently (T2-6).
        for k in ("tokens", "turns_h", "turns_approved"):
            check(f"bootstrap {k} matches the independent re-implementation",
                  r["intervals_90"][k] == independent_interval(r["per_block"], k))

        # Empty root: nothing estimable, no crash.
        os.makedirs(os.path.join(tmp, "empty"))
        e = t2.analyse(os.path.join(tmp, "empty"), order)
        check("empty root: 0 blocks, not estimable, k* = 4", e["n_complete"] == 0 and e["intervals_90"]["tokens"] is None
              and not e["tokens_positive"] and e["k_star"] == 4)

        # Determinism: two command-line runs byte-identical.
        outs = []
        for i in (1, 2):
            md, js = os.path.join(tmp, f"r{i}.md"), os.path.join(tmp, f"r{i}.json")
            subprocess.run([sys.executable, "-I", os.path.join(HERE, "t2_analysis.py"), "--root", root, "--order", order,
                            "--md", md, "--json", js], check=True, capture_output=True)
            outs.append((open(md, "rb").read(), open(js, "rb").read()))
        check("two runs byte-identical (markdown and JSON)", outs[0] == outs[1])
        if "--show" in sys.argv:
            print(outs[0][0].decode("utf-8"))

    failed = [n for n, ok in CHECKS if not ok]
    print(f"{len(CHECKS) - len(failed)}/{len(CHECKS)} checks passed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
