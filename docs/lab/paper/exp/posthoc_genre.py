"""POST HOC, EXPLORATORY (not preregistered): X2 genre adherence and the X4-X7 material genre mix.

Genre was not a scored X2 constraint. This script reads the saved X1/X2 projects only (no generation) and reports:
- how often each arm's project metadata preset equals the brief's preset (seed 1, and all seeds);
- an exact McNemar test (seed 1) and a Newcombe (1998, method 10) paired interval for the difference;
- Newcombe paired intervals for the preregistered X2 secondary constraints (tempo, key, metre at seed 1), which the
  preregistration promised and the original analysis did not compute;
- the composite weight profile used by `analyze` for the 240 X7 analyses (seeds 1-10).
usage: python -I posthoc_genre.py RUNDIR OUTDIR
"""
import json
import math
import os
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import load_project  # noqa: E402
from stats import mcnemar_exact, wilson  # noqa: E402


def newcombe_paired(a, b, c, d):
    """Newcombe (1998) method 10 interval for p1 - p2 with paired binary data.
    a = both yes, b = arm1 yes / arm2 no, c = arm1 no / arm2 yes, d = both no."""
    n = a + b + c + d
    p1, p2 = (a + b) / n, (a + c) / n
    l1, u1 = wilson(a + b, n)
    l2, u2 = wilson(a + c, n)
    den = math.sqrt((a + b) * (c + d) * (a + c) * (b + d))
    if den == 0:
        phi = 0.0
    else:
        num = a * d - b * c
        num = max(num - n / 2, 0.0) if num > 0 else num
        phi = num / den
    delta = p1 - p2
    lo = delta - math.sqrt(max(0.0, (p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2))
    hi = delta + math.sqrt(max(0.0, (u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2))
    return delta, (max(-1.0, lo), min(1.0, hi))


def table(pairs):
    a = sum(1 for x, y in pairs if x and y)
    b = sum(1 for x, y in pairs if x and not y)
    c = sum(1 for x, y in pairs if not x and y)
    d = sum(1 for x, y in pairs if not x and not y)
    return a, b, c, d


def main() -> int:
    run, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    here = os.path.dirname(os.path.abspath(__file__))
    briefs = json.load(open(os.path.join(here, "briefs.json"), encoding="utf-8"))["briefs"]
    gen = os.path.join(run, "gen")
    res = {"label": "post hoc, exploratory; genre was not a preregistered X2 constraint"}

    rows, per_seed = [], {"prose": Counter(), "structured": Counter()}
    for b in briefs:
        row = {"brief_id": b["brief_id"], "requested": b["preset"]}
        for arm in ("prose", "structured"):
            for s in (1, 2, 3):
                got = load_project(os.path.join(gen, f"{b['brief_id']}_{arm}_s{s}.mgproj"))["metadata"].get("preset")
                per_seed[arm][got == b["preset"]] += 1
                if s == 1:
                    row[arm] = got
        rows.append(row)
    pairs = [(r["structured"] == r["requested"], r["prose"] == r["requested"]) for r in rows]
    a, b_, c, d = table(pairs)
    k_s, k_p = a + b_, a + c
    delta, ci = newcombe_paired(a, b_, c, d)
    res["genre_seed1"] = {"structured_match": k_s, "prose_match": k_p, "n": len(rows),
                          "structured_wilson": wilson(k_s, len(rows)), "prose_wilson": wilson(k_p, len(rows)),
                          "table_a_b_c_d": [a, b_, c, d], "mcnemar_exact_p": mcnemar_exact(b_, c),
                          "difference_structured_minus_prose": delta, "newcombe_paired_95": ci}
    res["genre_all_seeds"] = {arm: {"match": v[True], "n": v[True] + v[False]} for arm, v in per_seed.items()}
    res["prose_seed1_preset_counts"] = dict(Counter(r["prose"] for r in rows).most_common())
    res["prose_seed1_fallbacks"] = [{"brief_id": r["brief_id"], "requested": r["requested"], "got": r["prose"]}
                                    for r in rows if r["prose"] != r["requested"]]
    res["prose_seed1_matches"] = [r["brief_id"] for r in rows if r["prose"] == r["requested"]]

    # Newcombe paired intervals for the preregistered X2 secondary constraints (seed 1).
    runs = [json.loads(l) for l in open(os.path.join(run, "x2_runs.jsonl"), encoding="utf-8")]
    s1 = {(r["brief_id"], r["arm"]): r for r in runs if r["seed"] == 1}
    sec = {}
    for con in ("tempo", "key", "metre"):
        prs = []
        for b in briefs:
            rs, rp = s1.get((b["brief_id"], "structured")), s1.get((b["brief_id"], "prose"))
            prs.append((bool(rs and rs["ok"] and rs[f"sat_{con}"]), bool(rp and rp["ok"] and rp[f"sat_{con}"])))
        t = table(prs)
        dl, cc = newcombe_paired(*t)
        sec[con] = {"table_a_b_c_d": list(t), "difference_structured_minus_prose": dl, "newcombe_paired_95": cc}
    res["x2_secondary_newcombe"] = sec

    # Composite weight profile used by analyze over the X7 pools (seeds 1-10).
    prof = Counter()
    for b in briefs:
        for s in range(1, 11):
            p = os.path.join(gen, f"{b['brief_id']}_prose_s{s}.mgproj.analyze.json")
            if os.path.exists(p):
                prof[json.load(open(p, encoding="utf-8"))["composite"].get("profile")] += 1
    res["x7_composite_profiles"] = dict(prof.most_common())

    json.dump(res, open(os.path.join(out, "posthoc_genre.json"), "w"), indent=1)
    print(json.dumps({k: v for k, v in res.items() if k != "prose_seed1_fallbacks"}, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
