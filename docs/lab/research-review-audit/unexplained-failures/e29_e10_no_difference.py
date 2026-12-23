"""E29 and E10: could the arms have differed at all? Counts, per brief, whether any seed, repair or search changed the scored value."""
import json, sys
from collections import Counter, defaultdict
root = sys.argv[1]
share, failed, evals, changed = defaultdict(set), defaultdict(set), Counter(), 0
for l in open(root + "/E29-r2/E-29/traces.jsonl", encoding="utf8"):
    t = json.loads(l); v = [e["note_share"] for e in t["evals"]]
    changed += len(set(v)) > 1; share[t["brief"]] |= set(v); evals[(t["arm"], len(v))] += 1
    for e in t["evals"]: failed[t["brief"]] |= set(e["failed"])
print("E29 runs whose score changed between evaluations:", changed, "of", sum(evals.values()))
print("  briefs with more than one score over all seeds, arms and evaluations:", [b for b in share if len(share[b]) > 1])
print("  briefs by score:", dict(Counter(str(sorted(s)) for s in share.values())))
print("  failed checks:", {b: sorted(f) for b, f in failed.items() if f}); print("  runs by arm and number of evaluations:", dict(evals))
out = Counter()
for l in open(root + "/E29-r2/E-29/traces.jsonl", encoding="utf8"):
    t = json.loads(l); out[(t["arm"], t["outcome"], "check failed" if t["evals"][0]["failed"] else "all met")] += 1
print("  how the runs ended:"); [print("    ", n, k) for k, n in sorted(out.items())]
c = json.load(open(root + "/E10-r2/E-10/cells.json", encoding="utf8"))
start = {(x["song"], x["seed"]): x for x in c if x["arm"] == "start"}
for arm in ("unguarded", "guarded", "random"):
    rows = [(x, start[(x["song"], x["seed"])]) for x in c if x["arm"] == arm]
    print(f"E10 {arm}: cells {len(rows)}, composite rose in {sum(x['composite'] > s['composite'] for x, s in rows)}, share of met checks changed in {sum(x['pass_rate'] != s['pass_rate'] for x, s in rows)}",
          [(x["song"], s["passes"], x["passes"], x["known"]) for x, s in rows if x["pass_rate"] != s["pass_rate"]], "flagged", sum(bool(x["flagged"]) for x, _ in rows))
