# Recovery check helper: seed-1 draw of 20 sample rows, looked up in pilot.json alone (plus the map for row->item).
import json, random, csv, os, sys
sys.path.insert(0, os.path.dirname(__file__)); from rows import load
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
doc = json.load(open(os.path.join(P, "pilot.json"), encoding="utf-8"))
items = {o["id"]: o for o in doc["items"]}
mp = {r["row_key"]: r for r in csv.DictReader(open(os.path.join(P, "pilot-map.tsv"), encoding="utf-8"), delimiter="\t")}
sample = [(rp, r) for rp in ["RP-250", "RP-252", "RP-257"] for r in [x for x in load(rp) if x["subtype"] != "c-none"][:200]]
for n, (rp, r) in enumerate(random.Random(1).sample(sample, 20), 1):
    m = mp[r["row_key"]]; o = items[m["item_id"]]; f = o["f"][int(m["finding_index"]) - 1]
    locs = "; ".join(doc["src"][l.split(":", 1)[0]] + ":" + l.split(":", 1)[1] for l in f[1].split(";"))
    print(f"{n}|{rp}|{r['row_key'][-40:]}|ROW:{r['summary'][:160]}\n   ->{o['id']} f{m['finding_index']} {m['kept_as']} act={o['act']}|CLAIM:{f[2] if isinstance(f[2], str) else 'archive count '+str(f[2])}\n   LOC-has-row:{(r['source_path'].split('@')[0]+':'+r['lines']) in locs}|ACC:{o.get('acc','')[:90]}")
