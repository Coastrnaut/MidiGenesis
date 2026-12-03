"""Analysis of X1 and X2 exactly as preregistered (preregistration.json). usage: python -I x12_analyze.py OUTDIR"""
import json
import os
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from stats import bootstrap_ci, holm, mcnemar_exact, median, wilcoxon_signed_rank, wilson  # noqa: E402


def main() -> int:
    out = sys.argv[1]
    runs = [json.loads(l) for l in open(os.path.join(out, "x2_runs.jsonl"), encoding="utf-8")]
    pairs = [json.loads(l) for l in open(os.path.join(out, "x1_pairs.jsonl"), encoding="utf-8")]
    res = {"attempts": {"x2_generations": len(runs), "x2_failed": sum(1 for r in runs if not r["ok"]),
                        "x1_pairs": len(pairs), "x1_failed": sum(1 for p in pairs if not p["ok"])}}

    # X1
    x1 = {}
    for kind in ("generate", "mgl_compile"):
        ps = [p for p in pairs if p["kind"] == kind]
        k = sum(1 for p in ps if p.get("identical_bytes"))
        ke = sum(1 for p in ps if p.get("identical_events"))
        x1[kind] = {"n": len(ps), "identical_bytes": k, "bytes_wilson": wilson(k, len(ps)),
                    "identical_events": ke, "failed": sum(1 for p in ps if not p["ok"])}
    by_input = defaultdict(set)
    for r in runs:
        if r["arm"] == "prose" and r["ok"]:
            by_input[r["brief_id"]].add(r["mid_sha256"])
    x1["seed_sensitivity"] = {"briefs": len(by_input),
                              "briefs_with_3_distinct_outputs": sum(1 for v in by_input.values() if len(v) == 3)}
    res["X1"] = x1

    # X2 primary: per brief mean over seeds of the fraction of {tempo, key} satisfied; failures count as 0.
    per = defaultdict(lambda: {"prose": [], "structured": []})
    for r in runs:
        v = 0.0 if not r["ok"] else (int(r["sat_tempo"]) + int(r["sat_key"])) / 2
        per[r["brief_id"]][r["arm"]].append(v)
    briefs = sorted(per)
    mp = [sum(per[b]["prose"]) / len(per[b]["prose"]) for b in briefs]
    ms = [sum(per[b]["structured"]) / len(per[b]["structured"]) for b in briefs]
    diffs = [s - p for s, p in zip(ms, mp)]
    w = wilcoxon_signed_rank(diffs)
    res["X2"] = {
        "n_briefs": len(briefs),
        "primary": {"mean_prose": sum(mp) / len(mp), "mean_structured": sum(ms) / len(ms),
                    "median_diff": median(diffs), "mean_diff": sum(diffs) / len(diffs),
                    "mean_diff_ci": bootstrap_ci(diffs), "wilcoxon": w},
    }
    # Secondary: each constraint, seed 1, McNemar exact; prose-only metre and duration with Wilson intervals.
    s1 = {(r["brief_id"], r["arm"]): r for r in runs if r["seed"] == 1}
    sec, ps_ = {}, []
    for c in ("tempo", "key", "metre"):
        b_ = c_ = kp = ks = 0
        for b in briefs:
            rp, rs = s1.get((b, "prose")), s1.get((b, "structured"))
            vp = bool(rp and rp["ok"] and rp[f"sat_{c}"])
            vs = bool(rs and rs["ok"] and rs[f"sat_{c}"])
            kp += vp
            ks += vs
            b_ += vs and not vp
            c_ += vp and not vs
        p = mcnemar_exact(b_, c_)
        ps_.append(p)
        sec[c] = {"prose": kp, "structured": ks, "n": len(briefs), "prose_wilson": wilson(kp, len(briefs)),
                  "structured_wilson": wilson(ks, len(briefs)), "discordant_struct_only": b_,
                  "discordant_prose_only": c_, "mcnemar_p": p}
    for c, padj in zip(("tempo", "key", "metre"), holm(ps_)):
        sec[c]["holm_p"] = padj
    allp = [r for r in runs if r["arm"] == "prose"]
    for c in ("metre", "duration"):
        k = sum(1 for r in allp if r["ok"] and r[f"sat_{c}"])
        sec[f"prose_{c}_all_seeds"] = {"k": k, "n": len(allp), "wilson": wilson(k, len(allp))}
    res["X2"]["secondary"] = sec
    # Sensitivity: exclude failed generations instead of counting them as 0.
    per2 = defaultdict(lambda: {"prose": [], "structured": []})
    for r in runs:
        if r["ok"]:
            per2[r["brief_id"]][r["arm"]].append((int(r["sat_tempo"]) + int(r["sat_key"])) / 2)
    d2 = [sum(v["structured"]) / len(v["structured"]) - sum(v["prose"]) / len(v["prose"])
          for v in per2.values() if v["structured"] and v["prose"]]
    res["X2"]["sensitivity_exclude_failures"] = {"n_briefs": len(d2), "wilcoxon": wilcoxon_signed_rank(d2)}
    json.dump(res, open(os.path.join(out, "x12_results.json"), "w", encoding="utf-8"), indent=1)
    print(json.dumps(res, indent=1)[:4000])
    return 0


if __name__ == "__main__":
    sys.exit(main())
