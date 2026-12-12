# Applies pending.tsv to the research ledger on main: each split item is one compact JSON line, edited in place,
# so every other byte stays as it is. blocked -> status pending plus a blockers note (the ledger has no blocked status).
import json, csv, sys
src, pend, out = sys.argv[1:4]
fix = {"RP-498": "Correction 2026-12-12 (RP-251): the 0 of 6 is velocity; notes per bar reached 1 of 6.",
       "RP-499": "Correction 2026-12-12 (RP-251): 24/24 and 19/24 count metrics that fell under shuffle, not invariance.",
       "RP-500": "Correction 2026-12-12 (RP-251): deviations 8 and 9 concern X4 and X6/X7, not X1."}
rows = {r["item"]: r for r in csv.DictReader(open(pend, encoding="utf-8"), delimiter="\t")}
lines = open(src, encoding="utf-8", newline="").read().split("\n")
done = set()
for i, l in enumerate(lines):
    s = l.lstrip()
    if not s.startswith('{"id":"RP-'): continue
    tail = "," if s.rstrip().endswith(",") else ""
    body = s.rstrip()[:-1] if tail else s.rstrip()
    f = json.loads(body)
    assert json.dumps(f, ensure_ascii=False, separators=(",", ":")) == body, f["id"]  # layout check
    r = rows.get(f["id"])
    if not r: continue
    st = r["status"]
    f["status"] = "done" if st == "done" else "pending"
    f["outcome"] = ("blocked: " if st == "blocked" else "") + r["claim_fix"] if r["claim_fix"] else st
    ev = r["evidence"] if r["evidence"] != "same" else prev_ev
    prev_ev = ev
    f["evidence"] = [e.strip() + " @research/paper" for e in ev.split(";")] + [r["source_branch"]]
    if f["id"] in fix: f["findings"] = [[a, lc, c + " " + fix[f["id"]]] for a, lc, c in f["findings"]]
    lines[i] = l[: len(l) - len(s)] + json.dumps(f, ensure_ascii=False, separators=(",", ":")) + tail
    done.add(f["id"])
assert done == set(rows), set(rows) - done
open(out, "w", encoding="utf-8", newline="").write("\n".join(lines))
json.load(open(out, encoding="utf-8"))
print("updated", len(done))
