# Builds the new research ledger from split.json: one pending research item per split item (ids from RP-259), the
# source dictionary at the top, and the 20 split parents RP-239..258 marked superseded. Existing features keep their
# bytes (the file stays one-space indented); each new item is written on one compact line. Writes ledger.new.json
# and id-map.tsv (lane item id -> RP id). Usage: python -I build_ledger.py
import json, os, re
H = os.path.dirname(os.path.abspath(__file__))
LED = os.path.join(H, "..", "..", "..", "paper", "ledger.json")
import subprocess  # base = the research ledger before the split (blob 9824f932 on main 01ca64a8a), not the working copy
BASE = "9824f9325c73fbac562b21a5dcee9bde1b1aad2c"
L = json.loads(subprocess.run(["git", "cat-file", "blob", BASE], cwd=H, capture_output=True, check=True).stdout.decode("utf-8")); S = json.load(open(os.path.join(H, "split.json"), encoding="utf-8"))
nums = [int(f["id"][3:]) for f in L["features"] if re.fullmatch(r"RP-\d+", f["id"])]
nxt = max(nums) + 1; first = nxt
def key(it):  # parent order, then measured, then the two sweeping items last
    p = it["parent"].split("|")[0]; last = {"P-INFO": 1, "P-REJ": 2}.get(it["id"], 0)
    return (last, int(p[3:]) if p.startswith("RP-") else 0, it["id"].count("-M"), it["id"])
items = sorted(S["items"], key=key); idmap = {}; new = []
for it in items:
    rid = f"RP-{nxt}"; nxt += 1; idmap[it["id"]] = rid
    meas = re.search(r"-M\d+$", it["id"]) is not None
    new.append({"id": rid, "title": it["t"], "kind": "research-result" if meas else "research", "priority": "P3",
                "status": "pending", "parent": it["parent"], "question": it["q"], "action": it["act"],
                "acceptance": it["acc"], "evidence": [], "rev": it["rev"], "findings": it["f"]})
last = nxt - 1
parents = [f"RP-{n}" for n in range(239, 259)]
for f in L["features"]:
    if f["id"] in parents:
        f["status"] = "superseded"
        f["superseded_by"] = f"rp-split 2026-12-12: its findings are now in RP-{first}..RP-{last} (field parent); dropped information-only rows per owner 2026-12-12"
L["split"] = {"note": "Research items RP-%d..RP-%d hold the review findings of 2026-12-12 in compact form. Each finding is [alias, locator, claim]: alias names the source row (legend in src '@a'), locator is <src key>:<lines> at rev, claim is the finding. Information-only rows were dropped by the owner (2026-12-12) except rejected ideas (one item, action rule) and measured results (kind research-result). The full row map stays on research/paper at docs/lab/idea-inventory/rp-split/full/rp-split-map.tsv." % (first, last),
              "src": "@@SRC@@"}
# working ids (pilot P-NNN, lane L3-012, L3b-M01) in titles, questions, acceptance and claims become RP ids
wid = re.compile(r"\b(?:former )?(P-\d{3}|P-M\d\d|P-REJ|P-INFO|L\db?-M?\d{2,3})\b")
# history wording (governance.no_round_wording ratchet): "Round 6" in new item text reads "cycle 6"; "round trip" etc. stay
rw = re.compile(r"\b([Rr])ound(s?)\b(?!\s*trip|-trip|-robin|\s*robin|\()")
def rid_text(t):
    if not isinstance(t, str): return t
    t = wid.sub(lambda m: idmap.get(m[1], m[0]), t)
    return rw.sub(lambda m: ("C" if m[1] == "R" else "c") + "ycle" + m[2], t)
for f in new:
    for k in ("title", "question", "acceptance"): f[k] = rid_text(f[k])
    f["findings"] = [[a, l, rid_text(c)] if isinstance(c, str) else [a, l, c] for a, l, c in f["findings"]]
left = sorted({m[1] for f in new for t in [f["title"], f["question"], f["acceptance"]] + [x[2] for x in f["findings"] if isinstance(x[2], str)] for m in wid.finditer(t)})
print("working ids left unmapped:", left)
ph = {}
for f in new: ph["@@" + f["id"] + "@@"] = json.dumps(f, separators=(",", ":"), ensure_ascii=False)
L["features"] += list(ph.keys())
txt = json.dumps(L, indent=1, ensure_ascii=False)
for k, v in ph.items(): txt = txt.replace(json.dumps(k), v, 1)
txt = txt.replace('"@@SRC@@"', json.dumps(S["src"], separators=(",", ":"), ensure_ascii=False), 1)
open(os.path.join(H, "ledger.new.json"), "w", encoding="utf-8", newline="\n").write(txt + "\n")
json.loads(txt)
with open(os.path.join(H, "id-map.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("split_item\trp_id\n"); [fh.write(f"{a}\t{b}\n") for a, b in idmap.items()]
b = len((txt + "\n").encode("utf-8")); st = {}
for f in L["features"]:
    if isinstance(f, dict): st[f["status"]] = st.get(f["status"], 0) + 1
st["pending"] = st.get("pending", 0) + len(new)
print(f"new items {len(new)} (RP-{first}..RP-{last}); ledger.new.json {b} bytes (limit 1,500,000); statuses {st}")
