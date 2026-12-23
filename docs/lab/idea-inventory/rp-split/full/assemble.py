# Cannot run again: its input files were deleted on 2026-12-23 (owner: "cleanup the 390 leftover files"). They are in Git at f35737a32e; the outputs are committed.
# Mechanical assembly of the full rp-split: resolves row references, merges the one P-REJ item, writes split.json and
# the map, and runs the checks (every row once; dropped set = frozen c-none minus rejected/measured; no actionable row
# dropped; measured results keep a locator and a denominator). Grouping and claims are hand-written in work/auth-*.json.
import json, re, os, sys, glob, collections, importlib.util
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
import lanerows
REV = "f91f77541"; DROPTAG = "dropped:owner-2026-12-12"
rows = lanerows.all_rows(); byref = {r["ref"]: r for r in rows}
used, items, errs = {}, [], []
def take(r, iid, fi, kind):
    if r["key"] in used: errs.append(f"row twice: {r['ref']} {r['key'][:60]} ({used[r['key']][0]} and {iid})")
    used[r["key"]] = (iid, fi, kind, r)
def refs(tok):
    m = re.fullmatch(r"(\d{3}a?)#(\d+)(?:-(\d+))?", tok)
    if not m: errs.append(f"bad ref {tok}"); return []
    out = []
    for n in range(int(m[2]), int(m[3] or m[2]) + 1):
        r = byref.get(f"{m[1]}#{n}")
        if r is None: errs.append(f"no row {m[1]}#{n}")
        else: out.append(r)
    return out
# 1. pilot fragments: resolve their code aliases inside the pilot pools (same rule as pilot/work/assemble.py)
P = os.path.join(H, "..", "pilot", "work")
pool = collections.defaultdict(list)
for rp in ("RP-250", "RP-252", "RP-257"):
    t = [r for r in rows if r["table"] == rp]
    pool[rp, "kept"] = [r for r in t if r["subtype"] != "c-none"][:200]
    pool[rp, "cnone"] = [r for r in t[:200] if r["subtype"] == "c-none"]
def expand(tok, cands):
    m = re.fullmatch(r"(.*?)(\d+)-(\d+)", tok); hits = []
    for r in cands:
        c = r["code"]
        if c == tok or (m and c.startswith(m[1]) and c[len(m[1]):].isdigit() and int(m[2]) <= int(c[len(m[1]):]) <= int(m[3])): hits.append(r)
    if not hits or (not m and len(hits) > 1): errs.append(f"pilot alias {tok}: {len(hits)} hits"); return []
    return hits
frags = []
for name in ("auth-RP-250.json", "auth-RP-252.json", "auth-RP-257.json", "auth-cnone.json"):
    for it in json.load(open(os.path.join(P, name), encoding="utf-8")):
        par = it.get("parent", "RP-" + name[8:11]).split("|"); kind = "cnone" if name == "auth-cnone.json" else "kept"
        cands = [r for rp in par for r in pool[rp, kind]]
        it["_hits"] = [[r for tok in f[0].split("|") for r in expand(tok, cands)] for f in it["f"]]
        it["parent"] = "|".join(par); it["_src"] = name; frags.append(it)
# pilot drops (pilot-map.tsv rows tagged dropped) are explicit drops of pilot c-none rows
pk = {(r["table"], r["key"]): r for r in rows if r["table"] in ("RP-250", "RP-252", "RP-257")}
for l in open(os.path.join(H, "..", "pilot", "pilot-map.tsv"), encoding="utf-8").read().splitlines()[1:]:
    c = l.split("\t")
    if len(c) > 1 and c[1] == DROPTAG:
        hit = [r for (t, k), r in pk.items() if k == c[0]]
        if len(hit) != 1: errs.append(f"pilot drop {c[0][:60]}: {len(hit)} rows")
        for r in hit:
            if r["subtype"] != "c-none": errs.append(f"actionable row dropped in pilot: {r['ref']}")
            take(r, DROPTAG, 0, "dropped")
# 2. lane fragments: references "<RP>#n" / "<RP>a#n"
for f in sorted(glob.glob(os.path.join(H, "work", "auth-L*.json"))):
    for it in json.load(open(f, encoding="utf-8")):
        it["_hits"] = [[r for tok in x[0].split("|") for r in refs(tok)] for x in it["f"]]
        it["_src"] = os.path.basename(f); frags.append(it)
# 3. merge: one P-REJ; DROP lists are explicit drops (c-none only)
rej = {"id": "P-REJ", "parent": set(), "t": "Rejected and superseded ideas: research writes a rejected-ideas section",
       "q": "Which ideas were rejected or superseded, and why, so they are not re-proposed?", "act": "rule",
       "acc": "Research writes one rejected-ideas section listing each idea below with its reason and authority, linked from the paper ledger.",
       "f": [], "_hits": []}
ids = set(); special = []
for it in frags:
    if it["id"] == "DROP":
        for hs in it["_hits"]:
            for r in hs:
                if r["subtype"] != "c-none": errs.append(f"actionable row in DROP: {r['ref']} ({r['subtype']})")
                take(r, DROPTAG, 0, "dropped")
        continue
    if it["id"] in ("FOLD", "INFO"):
        special.append(it); continue
    if it["id"] == "P-REJ":
        rej["f"] += it["f"]; rej["_hits"] += it["_hits"]; rej["parent"].update(it["parent"].split("|")); continue
    if it["id"] in ids: errs.append(f"duplicate item id {it['id']} ({it['_src']})")
    ids.add(it["id"]); items.append(it)
rej["parent"] = "|".join(sorted(rej["parent"])); items.append(rej)
for it in items:
    it["meas"] = bool(it.get("meas")) or it["id"].startswith("P-M") or re.search(r"-M\d+$", it["id"]) is not None
    for fi, hs in enumerate(it["_hits"], 1):
        if not hs: errs.append(f"empty finding {it['id']}#{fi}")
        for j, r in enumerate(hs):
            kind = "archive" if it["act"] == "archive" else "rejected" if it["id"] == "P-REJ" else "measured" if it["meas"] else ("claim" if j == 0 else "merged")
            if kind in ("rejected", "measured") and r["subtype"] != "c-none": kind = "claim" if j == 0 else "merged"
            take(r, it["id"], fi, kind)
# FOLD: duplicates join the item holding their original. Target "<ref>" = the finding holding that row (rows merged);
# target "<item id>" = one extra finding on that item (third element = its claim). INFO: actionable rows judged truly
# information-only (reason given); kept apart for a ruling, never in the owner-drop set.
where = {v[3]["ref"]: (v[0], v[1]) for v in used.values() if v[0] != DROPTAG}
byid = {it["id"]: it for it in items}
info = []
for sp in special:
    for x, hs in zip(sp["f"], sp["_hits"]):
        if sp["id"] == "INFO":  # kept as one actionable "decide" item: confirm nothing is left, or reopen
            if "P-INFO" not in byid:
                byid["P-INFO"] = {"id": "P-INFO", "parent": "", "t": "Actionable findings judged to need nothing further: confirm or reopen",
                    "q": "Is each finding below really finished, so it can close without new work?", "act": "decide",
                    "acc": "Each finding is confirmed closed with its reason, or reopened as its own item.", "f": [], "_hits": [], "_src": "INFO", "meas": False}
                items.append(byid["P-INFO"])
            it = byid["P-INFO"]; it["f"].append([x[0], x[1]]); it["_hits"].append(hs)
            it["parent"] = "|".join(sorted(set(filter(None, it["parent"].split("|"))) | {r["parent"] for r in hs}))
            for r in hs: take(r, "P-INFO", len(it["f"]), "info-reclassified"); info.append((r["ref"], x[1]))
            continue
        tgt = x[1]
        if "#" in tgt and tgt in where:
            iid, fi = where[tgt]; byid[iid]["_hits"][fi - 1] += hs
            for r in hs: take(r, iid, fi, "merged")
        elif tgt in byid:
            it = byid[tgt]; it["f"].append([x[0], x[2] if len(x) > 2 else "Same rows re-read in another table."]); it["_hits"].append(hs)
            for r in hs: take(r, tgt, len(it["f"]), "merged")
        else: errs.append(f"FOLD target {tgt} not found (refs {x[0][:40]})")
for it in items:
    if it["act"] == "archive": errs.append(f"archive item {it['id']} ({it['_src']}): no task; fold its rows (FOLD) or mark INFO")
# 4. checks against the frozen base
frozen = [l.split("\t") for l in open(os.path.join(H, "..", "all-rows-frozen.tsv"), encoding="utf-8").read().splitlines()[1:] if l]
fkeys = {k for k, _, _ in frozen}; fsub = {k: s for k, _, s in frozen}
miss = [k for k in fkeys if k not in used]
extra = [k for k in used if k not in fkeys]
dropped = {k for k, v in used.items() if v[2] == "dropped"}
cn = {k for k, s in fsub.items() if s == "c-none"}; rm = {k for k, v in used.items() if v[2] != "dropped"}  # c-none rows kept anywhere (P-REJ, measured, or a research item)
kept_cn = len(cn & rm) - sum(1 for v in used.values() if v[2] in ("rejected", "measured"))
bad_drop = sorted(k for k in dropped if fsub.get(k) != "c-none")
den = re.compile(r"\b\d+\s*(/|of|out of)\s*\d+|\bn\s*=\s*\d+|\b\d+(\.\d+)?\s*%|\b\d+\s+([\w-]+\s+){0,2}(rows|songs|runs|cells|items|entries|files|pairs|prompts|seeds|tests|arms|cases|keys|features|units|failures|outputs|subjects|validations|trials|edits|notes|tracks|bars|samples|participants|sources|papers|claims)\b", re.I)
nometer = [f"{it['id']}#{fi}" for it in items if it["meas"] for fi, f in enumerate(it["f"], 1) if not den.search(f[1])]
# 5. output: compact form, source dictionary by frequency
BLOB = dict(l.split("\t") for l in open(os.path.join(H, "blob-paths.tsv"), encoding="utf-8").read().splitlines()[1:] if l)
def pth(r):  # blob sources resolve to their path at the pinned rev (blob-paths.tsv); no source -> "(no file)"
    s = r["source_path"]
    if s.startswith("blob:"): return BLOB.get(s.split("@")[0][5:], s.split("@")[0])
    return s or "(no file)"
cnt = collections.Counter(pth(r) for it in items for hs in it["_hits"] for r in hs)
skey = {p: f"s{i}" for i, (p, _) in enumerate(cnt.most_common(), 1)}
def pairs(hs):  # one alias per source row, aligned with one locator per row (Codex 11.7.177 blind-read finding)
    return list(dict.fromkeys((r["code"], skey[pth(r)] + (":" + r["lines"] if r["lines"] else "")) for r in hs))
def loc(hs): return "|".join(l for _, l in pairs(hs))
def alias(f, hs): return "|".join(a for a, _ in pairs(hs))
out = []
for it in items:
    o = {"id": it["id"], "parent": it["parent"], "t": it["t"]}
    if it["act"] != "archive": o.update(q=it["q"], act=it["act"], acc=it["acc"])
    else: o["act"] = "archive"
    o["rev"] = REV
    o["f"] = [[alias(f, hs), loc(hs), len(hs)] if it["act"] == "archive" else [alias(f, hs), loc(hs), f[1]] for f, hs in zip(it["f"], it["_hits"])]
    out.append(o)
src = {"@a": ("Each finding is [aliases, locators, claim]; aliases and locators are '|'-separated and aligned (the n-th alias is at the n-th locator). "
    "Locator = <src key>:<lines> in the file named by src at the item's rev; '(no file)' means the row had no file location; <lines> may hold several ranges separated by ',' or ';'. "
    "Alias forms: iN = research idea R-IDEA-N; iN.rK = its residual K; cN = crosswalk claim CS-N; "
    "xN:K = row K of the crosswalk file whose name starts claude-ledger-crosswalk-codex-NNN (N zero-padded to 3; one file each: 009-010, 011-012, 013-014, 015, 016-017, 021, 022, 024..027); xc:K, xe:K, xr:K = row K of "
    "claude-ledger-crosswalk-codex.tsv, -eng.tsv, -eng-e1-remainder.tsv; wN:K and codex-wave-NNN:K = row K of Codex review wave N; "
    "e1:K = row K of eng-e1-remainder-receipts; CXnnn-mmmm = Codex exchange nnn, item mmmm; e1-gap:NA-nnnn = new ask nnnn of the E1 gap list; "
    "eng:/research: prefixes name the reader that recorded the id (#e5 = its fifth evidence entry, :child/:copyN = derived rows); "
    "any other alias is the row's own path:lines key.")}
src.update({k: p for p, k in skey.items()})
J = lambda x: json.dumps(x, separators=(",", ":"), ensure_ascii=False)
data = J({"src": src, "items": out}).encode("utf-8"); open(os.path.join(H, "split.json"), "wb").write(data)
with open(os.path.join(H, "rp-split-map.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("row_key\ttable\tsubtype\titem_id\tfinding_index\tkept_as\n")
    for k, t, s in frozen:
        v = used.get(k); fh.write(f"{k}\t{t}\t{s}\t{v[0] if v else 'UNMAPPED'}\t{v[1] if v else ''}\t{v[2] if v else ''}\n")
led = os.path.getsize(os.path.join(H, "..", "..", "..", "paper", "ledger.json"))
kinds = collections.Counter(v[2] for v in used.values())
print(f"items {len(out)} (measured {sum(1 for i in items if i['meas'])}, P-REJ findings {len(rej['f'])}); split.json {len(data)} bytes; ledger now {led}; sum {led + len(data)} vs 1500000")
print("rows", len(fkeys), "mapped", len(used), dict(kinds))
print("CHECK every row once:", "PASS" if not miss and not extra and not [e for e in errs if e.startswith('row twice')] else f"FAIL missing {len(miss)} extra {len(extra)}")
print("c-none rows kept inside research items:", kept_cn)
print("CHECK dropped == frozen c-none minus c-none rows kept (rejected, measured or in an item):", "PASS" if dropped == cn - rm else f"FAIL {len(dropped ^ (cn - rm))} differ")
print("CHECK no actionable row dropped:", "PASS" if not bad_drop else f"FAIL {len(bad_drop)}")
print("CHECK measured findings with locator:", "PASS" if all(o['f'] and all(x[1] for x in o['f']) for o, i in zip(out, items) if i['meas']) else "FAIL")
print("CHECK measured findings with a denominator:", "PASS" if not nometer else f"REVIEW {len(nometer)}: {' '.join(nometer[:40])}")
print("INFO (actionable rows judged information-only, need a ruling):", len(info))
print("errors", len(errs)); [print(" ", e) for e in errs[:60]]
if miss: print("  missing e.g.", [byk for byk in miss[:10]])
