"""POST HOC, EXPLORATORY (not preregistered): reference values for the two X7 endpoints.

Reads the saved `gen/*_prose_s{1..10}.mgproj.analyze.json` files (no generation, no analyze runs) and reports:
1. the fraction of non-dominated (ND) candidates outside a top 3 under a ranking that is random with respect to
   dominance: the exact expectation 1 - 3/N per brief, and a permutation null over the observed ND counts
   (20,000 draws, RNG seed 1), with P(null <= observed);
2. the mechanical floor (the top 3 are all ND whenever ND >= 3);
3. Kendall tau references: composite vs an equal-weight sum of the five objectives, random weighting vs random
   weighting of the five objectives, and composite vs random weightings (re-computed);
4. percentile bootstrap intervals (over briefs) for the median within-brief Spearman correlation of each objective pair.
usage: python -I posthoc_x7_null.py RUNDIR OUTDIR
"""
import json
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stats import bootstrap_ci, kendall_tau_b, median, spearman  # noqa: E402

X7_OBJ = [("harmony.chord_tone_ratio", 1), ("melody.motif_recurrence", 1), ("rhythm.groove_consistency", 1),
          ("arrangement.role_separation", 1), ("arrangement.register_collisions", -1)]


def value(d, k):
    v = d["metrics"].get(k)
    return None if v is None or v.get("unknown") else v.get("value")


def dirichlet(rng, k):
    g = [rng.gammavariate(1, 1) for _ in range(k)]
    s = sum(g)
    return [x / s for x in g]


def main() -> int:
    run, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    here = os.path.dirname(os.path.abspath(__file__))
    briefs = [b["brief_id"] for b in json.load(open(os.path.join(here, "briefs.json"), encoding="utf-8"))["briefs"]]
    pools = []
    for b in briefs:
        cands = []
        for s in range(1, 11):
            p = os.path.join(run, "gen", f"{b}_prose_s{s}.mgproj.analyze.json")
            if not os.path.exists(p):
                continue
            d = json.load(open(p, encoding="utf-8"))
            obj = [value(d, k) for k, _ in X7_OBJ]
            if any(v is None for v in obj):
                continue
            cands.append({"obj": [v * sg for v, (_, sg) in zip(obj, X7_OBJ)], "composite": d["composite"]["score"],
                          "profile": d["composite"].get("profile")})
        nd = [i for i, c in enumerate(cands)
              if not any(all(o >= v for o, v in zip(x["obj"], c["obj"])) and any(o > v for o, v in zip(x["obj"], c["obj"]))
                         for x in cands if x is not c)]
        top3 = sorted(range(len(cands)), key=lambda i: -cands[i]["composite"])[:3]
        pools.append({"brief": b, "cands": cands, "nd": nd, "top3": top3})

    obs = [len([i for i in p["nd"] if i not in p["top3"]]) / len(p["nd"]) for p in pools]
    observed = sum(obs) / len(obs)
    expect = sum(1 - 3 / len(p["cands"]) for p in pools) / len(pools)
    floor = sum((len(p["nd"]) - min(3, len(p["nd"]))) / len(p["nd"]) for p in pools) / len(pools)
    rng = random.Random(1)
    null = []
    for _ in range(20000):
        fr = []
        for p in pools:
            t3 = set(rng.sample(range(len(p["cands"])), 3))
            fr.append(len([i for i in p["nd"] if i not in t3]) / len(p["nd"]))
        null.append(sum(fr) / len(fr))
    null.sort()
    res = {"label": "post hoc, exploratory",
           "nd_outside_top3": {"observed_mean": observed, "random_ranking_expectation": expect,
                               "permutation_null_mean": sum(null) / len(null),
                               "permutation_null_95": [null[int(0.025 * len(null))], null[int(0.975 * len(null)) - 1]],
                               "p_null_le_observed": sum(1 for x in null if x <= observed + 1e-12) / len(null),
                               "floor_top3_all_nd": floor, "draws": len(null), "rng_seed": 1}}

    wr = random.Random(20261203)
    t_eq, t_rr, t_cr = [], [], []
    for p in pools:
        comp = [c["composite"] for c in p["cands"]]
        eq = [sum(c["obj"]) / len(X7_OBJ) for c in p["cands"]]
        t_eq.append(kendall_tau_b(comp, eq))
        for _ in range(200):
            w1, w2 = dirichlet(wr, len(X7_OBJ)), dirichlet(wr, len(X7_OBJ))
            s1 = [sum(w * o for w, o in zip(w1, c["obj"])) for c in p["cands"]]
            s2 = [sum(w * o for w, o in zip(w2, c["obj"])) for c in p["cands"]]
            t_rr.append(kendall_tau_b(s1, s2))
            t_cr.append(kendall_tau_b(comp, s1))
    ok = lambda v: [x for x in v if x == x]  # noqa: E731
    res["kendall_tau"] = {"composite_vs_equal_weights_median_over_briefs": median(ok(t_eq)),
                          "random_vs_random_weights_median": median(ok(t_rr)),
                          "composite_vs_random_weights_median": median(ok(t_cr)),
                          "composite_vs_random_share_below_0.5": sum(1 for x in ok(t_cr) if x < 0.5) / len(ok(t_cr)),
                          "random_vs_random_share_below_0.5": sum(1 for x in ok(t_rr) if x < 0.5) / len(ok(t_rr))}
    from collections import Counter
    res["composite_profiles"] = dict(Counter(c["profile"] for p in pools for c in p["cands"]).most_common())

    corr = {}
    for i in range(len(X7_OBJ)):
        for j in range(i + 1, len(X7_OBJ)):
            v = ok([spearman([c["obj"][i] for c in p["cands"]], [c["obj"][j] for c in p["cands"]]) for p in pools])
            corr[f"{X7_OBJ[i][0]}~{X7_OBJ[j][0]}"] = {"n_briefs": len(v), "median": median(v),
                                                      "bootstrap_95_of_median": bootstrap_ci(v, stat=median)}
    res["objective_correlation_medians"] = corr
    json.dump(res, open(os.path.join(out, "posthoc_x7_null.json"), "w"), indent=1)
    print(json.dumps(res, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
