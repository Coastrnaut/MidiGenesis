"""E59: compute the recorded composite again, then once more on the metrics known for every item (the guard check that the paper
says was not computed), then without the two metrics where a repeated pattern wins by its nature. Reads recorded calls only."""
import json, sys
from statistics import median
base = sys.argv[1] + "/"
W = {"harmony.scale_alignment": 2, "harmony.chord_tone_ratio": 2, "harmony.cadence_strength": 1, "melody.motif_recurrence": 2, "melody.stepwise_ratio": 1,
     "rhythm.meter_coherence": 1, "arrangement.role_separation": 1, "longform.energy_arc_fit": 2, "longform.theme_recurrence": 1, "longform.final_resolution": 1,
     "expression.velocity_range": 1, "rhythm.groove_consistency": 2, "arrangement.section_contrast": 1}   # analysis.cpp:637-654
steps = json.load(open(base + "steps.json", encoding="utf8"))
rows = [("songs", i) for i in steps["items"]] + [(i["set"], i) for i in steps["controls"]]
val, rec = {}, {}
for s, i in rows:
    r = json.load(open(f"{base}recorded/call-{i['calls']['analyze']:04d}.json", encoding="utf8"))["result"]
    val.setdefault(s, []).append({m["id"]: m["value"] for m in r["report"]["metrics"] if m["id"] in W and not m["unknown"]})
    rec.setdefault(s, []).append(r["composite"]["score"])
score = lambda v, keys: sum(W[k] * v[k] for k in keys if k in v) / sum(W[k] for k in keys if k in v)
auc = lambda a, b: sum((x > y) + (x == y) / 2 for x in a for y in b) / (len(a) * len(b))
gap = max(abs(score(v, sorted(W)) - x) for s in val for v, x in zip(val[s], rec[s]))
print(f"items {len(rows)}; largest gap between the score computed here and the recorded one: {gap:.1e}")
common = [k for k in W if all(k in v for s in val for v in val[s])]
print("known for every item:", ", ".join(common)); print("known for the songs only:", [k for k in W if all(k in v for v in val["songs"]) and k not in common])
print(f"{'metric':32}" + "".join(f"{s:>10}" for s in val))
for k in W: print(f"{k:32}" + "".join(f"{median([v[k] for v in val[s] if k in v]):10.3f}" if any(k in v for v in val[s]) else f"{'unknown':>10}" for s in val))
def show(name, keys):
    x = {s: [score(v, keys) for v in val[s]] for s in val}
    print(f"{name}: " + "; ".join(f"songs over {s} {auc(x['songs'], x[s]):.3f}" for s in val if s != "songs"))
show("as recorded", list(W)); show("common metrics only", common)
for k in common: show(f"common without {k}", [c for c in common if c != k])
show("common without motif, groove and scale", [c for c in common if c not in ("melody.motif_recurrence", "rhythm.groove_consistency", "harmony.scale_alignment")])
print("different control files:", {s: len({c["sha256"] for c in json.load(open(base + "controls.json"))["controls"] if c["kind"] == s}) for s in ("chord", "arpeggio", "random")})
