"""Resolve the anti-join: every full-review item with a verdict that the ledger does not yet name goes to one of
   trace-notes.tsv  (id, note): one row per MG; the MG that holds the item's work, note "full review traces: <ids>"
   alloc-extra.tsv  (alloc format, no header): items whose work was really dropped, grouped into new ids
   no-trace.tsv     (item_set, item_id, verdict, reason): no ledger change; listed in the closing record.
Usage: python -I trace.py OUT_DIR LEDGER_JSON   (reads OUT_DIR/aj/anti-join-missing.tsv, ledger-commands.txt,
alloc-final.tsv, alloc-recorded.tsv, amend-final2.tsv, map-final.tsv, full-review.tsv; writes into OUT_DIR)."""
import csv
import json
import os
import re
import sys
from collections import OrderedDict, defaultdict

out_dir, ledger_path = sys.argv[1], sys.argv[2]
P = lambda f: os.path.join(out_dir, f)
rd = lambda f: list(csv.DictReader(open(P(f), encoding="utf-8"), delimiter="\t"))
states = {f["id"]: f["state"] for f in json.load(open(ledger_path, encoding="utf-8"))["features"]}
aj = rd("aj/anti-join-missing.tsv")

# the commands file says what the fold did with each item
sec, cur = {}, None
for line in open(P("ledger-commands.txt"), encoding="utf-8"):
    m = re.match(r"## (\S+) (.+?) verdict=", line)
    if m:
        cur = (m.group(1), m.group(2))
        sec[cur] = []
    elif cur and line.strip():
        sec[cur].append(line.strip())

# batch rows that already carry an item (by key or by "<set> <item>" in the note) -> MG
key_mg = dict(l.rstrip("\n").split("\t")[:2] for l in open(P("map-final.tsv"), encoding="utf-8") if "\t" in l)
carried = {}
for f in ("alloc-final.tsv", "alloc-recorded.tsv"):
    for l in open(P(f), encoding="utf-8"):
        c = l.rstrip("\n").split("\t")
        if len(c) > 6 and c[0] in key_mg:
            carried[c[0]] = key_mg[c[0]]
            for s_, i_ in re.findall(r"(\w+)[ :]([A-Za-z0-9][\w.:|/-]*)", c[6] + " " + c[5]):
                carried.setdefault(f"{s_}:{i_}", key_mg[c[0]])
for l in open(P("amend-final2.tsv"), encoding="utf-8"):
    c = l.rstrip("\n").split("\t")
    m = re.search(r"full review (\S+) (\S+)", c[-1]) if len(c) > 3 else None
    if m and re.fullmatch(r"MG-\d+", c[0]):
        carried.setdefault(f"{m.group(1)}:{m.group(2)}", c[0])

NO_TRACE = ("covered", "delivered", "fits", "already_met", "bundle_ok", "holdout_sealed", "keep")
notes, extra, none_ = defaultdict(list), OrderedDict(), []


def mg_of(r):
    m = re.search(r"MG-\d+", r["target"] or "")
    return m.group(0) if m and m.group(0) in states else ""


def text_of(r):
    for c in ("ac_text", "residual", "observable", "reason"):
        t = (r.get(c) or "").strip(" -")
        if t:
            return re.sub(r"\s+", " ", t)
    return re.sub(r"\s+", " ", r["verdict"])


for r in aj:
    k = (r["item_set"], r["item_id"])
    v = r["verdict"]
    base = re.split(r"[:\s]", v.strip())[0].lower()
    tags = " ".join(sec.get(k, []))
    mg = mg_of(r)
    hit = carried.get(f"{k[0]}:{k[1]}")
    if hit:
        notes[hit].append(f"{k[0]} {k[1]}")
    elif "# COMPANION" in tags:
        none_.append([*k, v, "companion evidence only (Codex handoff-2), certifies nothing"])
    elif "# HOLDOUT-SEALED" in tags:
        none_.append([*k, v, "holdout_sealed (MG-649): unreviewable until the holdout release"])
    elif "# PROVISIONAL" in tags:
        none_.append([*k, v, "provisional already_met (DRAFT-W4/03c and lead-listed rows); listed, no ledger change"])
    elif "# REPLAY" in tags:
        none_.append([*k, v, "research_only ruling removed the whole CAP from the engineering allocation"])
    elif "without would_fail_on_plant" in tags or base == "supported":
        # claimed covered without a plant proof: not a pass; the claim is traced on the target MG
        (notes[mg].append(f"{k[0]} {k[1]} (covered claim, plant proof missing)") if mg else
         none_.append([*k, v, "covered claim without plant proof and without an MG target"]))
    elif base in ("fits", "bundle_ok", "already_met") or (base in NO_TRACE and "has no MG id" in tags):
        none_.append([*k, v, f"{base}: no ledger change (target {r['target'] or '-'})"])
    elif "# CODED-PENDING" in tags and v != "wrong_target:new" and mg and states.get(mg) != "pass":
        notes[mg].append(f"{k[0]} {k[1]} (work coded in pending {mg})")
    elif "AC row of" in tags:          # PG/DRAFT can_allocate rows: one new id per group
        g = re.search(r"AC row of (\S+?);", tags).group(1)
        extra.setdefault(("group", g), []).append(r)
    elif v == "wrong_target:new" or "# CODED-PENDING" in tags or base in ("partial", "not_delivered", "not_covered"):
        extra.setdefault(("capability" if v == "wrong_target:new" else "residual", mg or r["target"] or k[1]), []).append(r)
    elif mg:
        notes[mg].append(f"{k[0]} {k[1]}")
    else:
        none_.append([*k, v, "no MG target and no work named; listed"])

# a fits/already_met item whose group gets its new id here is traced in that id's note (no AC added)
ride = defaultdict(list)
for row in list(none_):
    g = re.search(r"target (\S+?)\)", row[3])
    if g and ("group", g.group(1)) in extra:
        ride[("group", g.group(1))].append(f"{row[0]} {row[1]} ({row[2]})")
        none_.remove(row)
clean = lambda t: re.sub(r"\s+", " ", str(t)).strip()
with open(P("trace-notes.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    for mg, ids in notes.items():
        fh.write(f"{mg}\tfull review traces: {'; '.join(ids)}\n")
slugs = {f["slug"] for f in json.load(open(ledger_path, encoding="utf-8"))["features"]} | {l.split("\t")[2] for f in ("alloc-final.tsv", "alloc-recorded.tsv") for l in open(P(f), encoding="utf-8")
         if l.count("\t") > 2}
with open(P("alloc-extra.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    for (kind, g), rs in extra.items():
        deps = g if re.fullmatch(r"MG-\d+", g) and g in states else "none"
        acc = " | ".join(f"AC-{i}: {text_of(r)} [{r['item_set']} {r['item_id']}]" for i, r in enumerate(rs, 1))
        sl = re.sub(r"[^a-z0-9]+", "-", f"full-review-{kind}-{g}".lower()).strip("-")[:60]
        n = 1
        while sl in slugs:
            n += 1
            sl = f"{sl[:56]}-{n}"
        slugs.add(sl)
        what = {"group": f"Full-review group {g}", "capability": f"Wrong-target asks near {g}",
                "residual": f"Full-review residuals near {g}"}[kind]
        fh.write("\t".join(clean(c) for c in [
            f"extra:{kind}:{g}", f"{what} ({len(rs)} asks)", sl, deps,
            f"{what}: asks the full review kept that no batch row carried", acc,
            "full review traces: " + "; ".join([f"{r['item_set']} {r['item_id']}" for r in rs] + ride.get((kind, g), [])),
            "Backlog"]) + "\n")
with open(P("no-trace.tsv"), "w", encoding="utf-8", newline="\n") as fh:
    fh.write("item_set\titem_id\tverdict\treason\n")
    for row in none_:
        fh.write("\t".join(clean(c) for c in row) + "\n")
n_notes = sum(len(v) for v in notes.values())
n_extra = sum(len(v) for v in extra.values()) + sum(len(v) for v in ride.values())
print(f"anti-join {len(aj)}: trace-notes {n_notes} items in {len(notes)} MG rows; alloc-extra {n_extra} items in "
      f"{len(extra)} new ids; no-trace {len(none_)}; unaccounted {len(aj) - n_notes - n_extra - len(none_)}")
