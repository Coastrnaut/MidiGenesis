"""Draw the blind second-screening sample (RP-648, RP-649).

Run from the repository root:  python -I docs/lab/research-review-audit/rp-second-screening-sample.py
Writes two files next to this script:
  rp-second-screening-sheet.tsv  what the second screener sees
  rp-second-screening-key.tsv    the first screener's decision; not opened before the second decisions are committed
The script prints counts of sampled rows only, never a decision.
"""
import csv
import json
import math
import random

SEED = 648649
SHARE = 0.10
LITERATURE = "docs/lab/paper/evidence/literature/"
OUT = "docs/lab/research-review-audit/rp-second-screening-"

tables = []
for number in range(4, 21):
    tables.append("C%02d" % number)
    if number == 16:
        tables.append("C16-R2")

sheet = [["id", "claim", "reason", "work_key", "year", "title"]]
key = [["id", "stance", "decision", "exclusion_reason", "table_line"]]
texts = []

for table in tables:
    claim = table[:3]
    with open(LITERATURE + "screening-redteam-" + table + ".csv", encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    size = math.ceil(SHARE * len(rows))
    # One generator per table, so a table's sample does not depend on the other tables.
    picked = random.Random(str(SEED) + table).sample(range(len(rows)), size)
    for order, index in enumerate(picked, start=1):
        row = rows[index]
        row_id = table + "-%03d" % order
        reason = row["reason"].split("-")[-1]
        sheet.append([row_id, claim, reason, row["work_key"], row["year"], " ".join(row["title"].split())])
        key.append([row_id, row["stance"], row["decision"], " ".join(row["exclusion_reason"].split()), index + 1])
    print(table, "rows", len(rows), "sample", size)
    if table == claim:
        with open(LITERATURE + claim + ".json", encoding="utf-8") as f:
            first = json.load(f)
        texts.append("# " + claim + " claim: " + first["claim_text"])
        for item in first["reasons"]:
            texts.append("# " + item["id"] + ": " + item["text"])

criteria = [
    "# Blind second screening sheet. Fixed before any decision:",
    "# I  include: from its title (or abstract/copy) the work itself reports evidence (experiment, measurement, proof,",
    "#    systematic review, or the governing standard) that directly tests the reason or its opposite; read in full.",
    "# R  exclude, on topic: same subject as the reason, but another question, only a proposal, a weaker or duplicate item.",
    "# X  exclude, off topic: does not bear on the reason.",
    "# C  cannot decide from what is available. No row number, stance or decision of the first screener is shown.",
    "# The reason column is the search the work came from; 'claim' means the whole claim. Texts are the first version.",
]

with open(OUT + "sheet.tsv", "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(criteria + texts) + "\n")
    for row in sheet:
        f.write("\t".join(row) + "\n")
with open(OUT + "key.tsv", "w", encoding="utf-8", newline="\n") as f:
    for row in key:
        f.write("\t".join(str(cell) for cell in row) + "\n")
