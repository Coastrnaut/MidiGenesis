# Mechanical assembly and byte counting for the rp-split pilot. Grouping and claims are hand-written in auth-*.json.
import json, re, collections, sys, os
sys.path.insert(0, os.path.dirname(__file__))
from rows import load, code
W = os.path.dirname(__file__); OUT = os.path.dirname(W)
RECS = ["RP-250", "RP-252", "RP-257"]; REV = "f91f77541"
kept, cnone = {}, {}
for rp in RECS:
    rows = load(rp)
    kept[rp] = [r for r in rows if r["subtype"] != "c-none"][:200]
    cnone[rp] = [r for r in rows[:200] if r["subtype"] == "c-none"]
def expand(tok, pool):
    m = re.fullmatch(r"(.*?)(\d+)-(\d+)", tok)
    hits = []
    for rp, r in pool:
        c = code(r)
        if c == tok: hits.append((rp, r))
        elif m and c.startswith(m[1]) and c[len(m[1]):].isdigit() and int(m[2]) <= int(c[len(m[1]):]) <= int(m[3]): hits.append((rp, r))
    if not hits or (not m and len(hits) > 1): sys.exit(f"alias {tok}: {len(hits)} hits")
    return hits
items, used = [], {}
for name in ["auth-RP-250.json", "auth-RP-252.json", "auth-RP-257.json", "auth-cnone.json"]:
    for it in json.load(open(os.path.join(W, name), encoding="utf-8")):
        parents = it.get("parent", "RP-" + name[8:11]).split("|")
        pool = [(rp, r) for rp in parents for r in (cnone[rp] if name == "auth-cnone.json" else kept[rp])]
        it["parent"] = "|".join(parents); it["_f"] = []
        for fi, f in enumerate(it["f"], 1):
            hits = [h for tok in f[0].split("|") for h in expand(tok, pool)]
            for rp, r in hits:
                k = (rp, r["row_key"])
                if k in used: sys.exit(f"row twice: {k}")
                used[k] = (it["id"], fi, "archive" if it["act"] == "archive" else ("claim" if (rp, r) == hits[0] else "merged"))
            it["_f"].append((f, hits))
        items.append(it)
# source dictionary: most-used paths get the shortest keys
def path(r): s = r["source_path"]; return s.split("@")[0] if s.startswith("blob:") else s
cnt = collections.Counter(path(r) for it in items for _, hits in it["_f"] for _, r in hits)
skey = {p: f"s{i}" for i, (p, _) in enumerate(cnt.most_common(), 1)}
src = {"@a": "i=research:R-IDEA-;c=CS-;x9|x13|x24|x25..=claude-ledger-crosswalk-codex-NNN.tsv:;xc=..-codex.tsv:;xe=..-eng.tsv:;xr=..-eng-e1-remainder.tsv:;w19..=codex-wave-NNN:;e1=eng-e1-remainder-receipts:;.rN=:resN;A-B=range"}
src.update({k: p for p, k in skey.items()})
def loc(hits):
    seen = []
    for _, r in hits:
        l = skey[path(r)] + ":" + r["lines"]
        if l not in seen: seen.append(l)
    return ";".join(seen)
out_items = []
for it in items:
    o = {"id": it["id"], "parent": it["parent"], "t": it["t"]}
    if it["act"] != "archive": o.update(q=it["q"], act=it["act"], acc=it["acc"])
    else: o["act"] = "archive"
    o["rev"] = REV
    o["f"] = [[f[0], loc(h), len(h)] if it["act"] == "archive" else [f[0], loc(h), f[1]] for f, h in it["_f"]]
    out_items.append(o)
doc = {"src": src, "items": out_items}
J = lambda x: json.dumps(x, separators=(",", ":"), ensure_ascii=False)
data = J(doc).encode("utf-8"); open(os.path.join(OUT, "pilot.json"), "wb").write(data)
# map
with open(os.path.join(OUT, "pilot-map.tsv"), "w", encoding="utf-8", newline="") as fh:
    fh.write("row_key\titem_id\tfinding_index\tkept_as\n")
    for rp in RECS:
        for r in kept[rp] + cnone[rp]:
            k = (rp, r["row_key"])
            if k in used: fh.write(f"{r['row_key']}\t{used[k][0]}\t{used[k][1]}\t{used[k][2]}\n")
            elif r["subtype"] == "c-none": fh.write(f"{r['row_key']}\tdropped:owner-2026-12-12\t\tdropped\n")
            else: sys.exit(f"kept row unmapped: {k}")
# bytes
B = lambda x: len(J(x).encode("utf-8"))
grp = lambda o: "rej" if o["id"] == "P-REJ" else "meas" if o["id"].startswith("P-M") else "archive" if o["act"] == "archive" else "main"
stats = collections.defaultdict(lambda: collections.Counter())
for o in out_items:
    g = grp(o); fb = B(o["f"]); hb = B(o) - fb
    stats[g]["items"] += 1; stats[g]["head"] += hb; stats[g]["find"] += fb; stats[g]["rows"] += sum(x[2] if g == "archive" else 0 for x in o["f"])
    stats[g]["nf"] += len(o["f"])
    if g in ("main", "archive"): stats["rec:" + o["parent"]]["bytes"] += B(o) + 1
rows_in = collections.Counter(v[0] for v in used.values())
for g in ("main", "rej", "meas"): stats[g]["rows"] = sum(1 for k, v in used.items() if grp(next(o for o in out_items if o["id"] == v[0])) == g)
print("total", len(data), "src", B(src), "items-array", B(out_items))
for g, s in stats.items(): print(g, dict(s))
cls = collections.Counter(v[2] for v in used.values()); print("kept_as", cls, "dropped", sum(len(cnone[rp]) for rp in RECS) - sum(1 for k,v in used.items() if grp(next(o for o in out_items if o["id"]==v[0])) in ("rej","meas")))
for rp in RECS: print(rp, "cnone in 1-200", len(cnone[rp]), "rej", sum(1 for (p,_),v in used.items() if p==rp and v[0]=="P-REJ"), "meas", sum(1 for (p,_),v in used.items() if p==rp and v[0].startswith("P-M")))
