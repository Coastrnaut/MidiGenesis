# Applies pending.tsv to the research ledger: each record is edited in its own place and layout (one compact line, or
# an indented block), so every other byte stays as it is. blocked -> status pending plus a blockers note (the ledger has no blocked status).
import json, csv, sys
src, pend, out = sys.argv[1:4]
fix = {"RP-498": "Correction 2026-12-12 (RP-251): the 0 of 6 is velocity; notes per bar reached 1 of 6.",
       "RP-499": "Correction 2026-12-12 (RP-251): 24/24 and 19/24 count metrics that fell under shuffle, not invariance.",
       "RP-500": "Correction 2026-12-12 (RP-251): deviations 8 and 9 concern X4 and X6/X7, not X1."}
# Text fixes L1-L8 of specs/rp-723-ledger-hygiene/status.md; they change no status.
title = {"RP-094": "Evidence C15-R1: explicit chord context defines chord-relative pitch measures",
         "RP-095": "Evidence C15-R2: motif and theme conditioning with development operations produce measurable recurrence",
         "RP-096": "Evidence C15-R3: phrase- and section-level repetition and variation are measurable",
         "RP-097": "Evidence C15-R4: per-part pitch ranges are an enforceable constraint",
         "RP-105": "Evidence C17-R4: a tonal-tension contour can be targeted per bar for a section of fixed length",
         "RP-132": "Argument C15: harmonic context and motif plans make melody-structure measures settable and checkable (guards, not quality scores)",
         "RP-135": "Argument C18: a shared album plan as a design proposal for checkable cross-track constraints (album layer shipped later, not evaluated)"}
baseline = (" (Dated note 2026-12-12: the baseline already met this target, so the line tested nothing; the C15 review recorded "
            "RP-094 5 verified/5 direct, RP-095 3/3, RP-096 4/3, RP-097 3/1.)")
accept = {**{i: baseline for i in ("RP-094", "RP-095", "RP-096", "RP-097")}, "RP-132": " (Dated note 2026-12-12: the node lives in argument-nodes/C15.md.)"}
report = ("independent verification report was kept in a scratchpad and is not in the repository (dated note 2026-12-12, RP-485 rule 7); "
          "byte-identical reruns are recorded in specs/rp-164-x8-recorded-plans/status.md lines 13-15")
rows = {r["item"]: r for r in csv.DictReader(open(pend, encoding="utf-8"), delimiter="\t")}
compact = lambda f: json.dumps(f, ensure_ascii=False, separators=(",", ":"))
block = lambda f: json.dumps(f, ensure_ascii=False, indent=1).replace("\n", "\n  ")
lines = open(src, encoding="utf-8", newline="").read().split("\n")
done, fixed, i, prev_ev = set(), set(), 0, ""
while i < len(lines):
    if lines[i].startswith('  {"id":"RP-'): end, write = i, compact
    elif lines[i] == "  {" and lines[i + 1].startswith('   "id": "RP-'):
        end, write = next(k for k in range(i, len(lines)) if lines[k] in ("  }", "  },")), block
    else: i += 1; continue
    text = "\n".join(lines[i:end + 1])[2:]
    tail = "," if text.endswith(",") else ""
    body = text[:-1] if tail else text
    f = json.loads(body)
    r = rows.get(f["id"])
    if r or f["id"] in title or f["id"] == "RP-164":
        assert write(f) == body, f["id"]  # layout check
    if f["id"] in title or f["id"] == "RP-164":
        f["title"] = title.get(f["id"], f["title"])
        if f["id"] in accept and accept[f["id"]] not in f["acceptance"]: f["acceptance"] += accept[f["id"]]
        if f["id"] == "RP-164": f["evidence"][2] = report
        fixed.add(f["id"])
    if r:
        st = r["status"]
        f["status"] = "done" if st == "done" else "in_progress" if f["status"] == "in_progress" else "pending"
        f["outcome"] = ("blocked: " if st == "blocked" else "") + r["claim_fix"] if r["claim_fix"] else st
        ev = r["evidence"] if r["evidence"] != "same" else prev_ev
        prev_ev = ev
        f["evidence"] = [e.strip() + " @research/paper" for e in ev.split(";")] + [r["source_branch"]]
        if f["id"] in fix: f["findings"] = [[a, lc, c + " " + fix[f["id"]]] for a, lc, c in f["findings"]]
        done.add(f["id"])
    if r or f["id"] in fixed: lines[i:end + 1] = ("  " + write(f) + tail).split("\n")
    i += len(write(f).split("\n")) if (r or f["id"] in fixed) else end - i + 1
assert done == set(rows), set(rows) - done
assert fixed == set(title) | {"RP-164"}
open(out, "w", encoding="utf-8", newline="").write("\n".join(lines))
json.load(open(out, encoding="utf-8"))
print("updated", len(done))
