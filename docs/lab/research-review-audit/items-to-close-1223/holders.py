# Prints the state of every item named as a holder on items-to-close-1223.md.
# Usage: python -X utf8 -I holders.py RESEARCH_LEDGER ENGINEERING_LEDGER PAGE
import json
import re
import sys

research, engineering, page = sys.argv[1:4]
state = {}
for f in json.load(open(research, encoding="utf8"))["features"]:
    state[f["id"]] = f["status"]
for f in json.load(open(engineering, encoding="utf8"))["features"]:
    state[f["id"]] = f["state"]

rows = [line for line in open(page, encoding="utf8") if re.match(r"\| RP-\d+ \| (repeat|not worth it|model run) \|", line)]
listed = {re.match(r"\| (RP-\d+)", row).group(1) for row in rows}
print(len(rows), "rows,", len(listed), "different items")
for row in rows:
    cells = [c.strip() for c in row.strip().strip("|").split("|")]
    item, group, holders, safe = cells[:4]
    names = re.findall(r"(?:RP|MG)-\d+", holders)
    parts = []
    for name in names:
        mark = " ON A CLOSING LIST" if name in listed else ""
        parts.append(f"{name} {state.get(name, 'ABSENT')}{mark}")
    # A safe row must not lean on an item that is itself being closed or does not exist.
    bad = safe.startswith("yes") and any("LIST" in p or "ABSENT" in p for p in parts)
    print("CHECK" if bad else "ok", item, group, safe, "; ".join(parts))
