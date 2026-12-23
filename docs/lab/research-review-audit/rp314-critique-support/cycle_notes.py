"""Check the 38 statements in the 13 lab-cycle notes against the cycle reports (RP-314). Standard library only.

Reads docs/lab/cycles/*/report.json and cycle-notes.tsv beside this file (hand verdicts); writes nothing.
Run from the repository root:  python -I docs/lab/research-review-audit/rp314-critique-support/cycle_notes.py
The column "test" is a Python expression on the record: r = report, c = the named candidate, t = the bands,
v = the candidate's values, valid = all valid candidates.
"""
import csv
import glob
import json
import os
import random

here = os.path.dirname(os.path.abspath(__file__))
reports = {}
for path in glob.glob("docs/lab/cycles/*/report.json"):
    report = json.load(open(path, encoding="utf-8"))
    reports[report["brief"]] = report
rows = list(csv.DictReader(open(os.path.join(here, "cycle-notes.tsv"), encoding="utf-8"), delimiter="\t"))


def inside(value, band):
    return band["low"] <= round(value, 4) <= band["high"] or band["low"] <= value <= band["high"]


per_cycle, differ = {}, []
for row in rows:
    r = reports[row["candidate"].rsplit("-", 1)[0]]
    c = next(x for x in r["candidates"] if x["id"] == row["candidate"])
    names = {"r": r, "c": c, "t": r["targets"], "v": c["values"], "inside": inside,
             "valid": [x for x in r["candidates"] if x["status"] == "valid"]}
    found = "supported" if eval(row["test"], names) else "contradicted"
    if found != row["verdict"]:
        differ.append((row["no"], row["verdict"], found))
    per_cycle.setdefault(r["brief"], []).append(row["verdict"] == "supported")
print("statements", len(rows), "supported", sum(x["verdict"] == "supported" for x in rows), "notes", len({x["candidate"] for x in rows}))
print("hand verdict and test differ:", differ)
for name, marks in sorted(per_cycle.items()):
    print(" ", name, sum(marks), "of", len(marks))
shares = [sum(m) / len(m) for _, m in sorted(per_cycle.items())]
draw = random.Random(314)
means = sorted(sum(draw.choices(shares, k=len(shares))) / len(shares) for _ in range(10000))
print(f"mean share over {len(shares)} cycles {sum(shares) / len(shares):.3f}, 95% interval {means[249]:.3f} to {means[9749]:.3f}")
print("second look at:", sorted(random.Random(314).sample(range(1, len(rows) + 1), round(len(rows) / 5))))
