"""E50: which error codes carry a hint that the mechanical repairer can act on?

The repairer (src/mgl/repair_turn.cpp at 3190b5597) acts on a hint only when it reads "did you mean X?".
This script reads every recorded repair call at the level "hint" and counts, per error code, the items with such a hint.
Read only. Usage: python -I -X utf8 summary-claims-after-corrections-e50.py [folder of the run]
"""
import collections
import json
import pathlib
import sys

run = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "C:/GIT/MidiGenesis-out/rc1/offline/E50-r2/E-50")
codes = {row["code"]: row for row in json.loads((run / "per-code.json").read_text(encoding="utf-8"))}
seen = collections.defaultdict(collections.Counter)
skipped = 0
for path in sorted((run / "recorded").glob("call-*.json")):
    try:
        call = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError:
        skipped += 1
        continue
    result = call.get("result") or {}
    sent = result.get("sent") or {}
    if call.get("command") != "mgl repair" or "hint" not in sent or "fixes" in sent:
        continue
    hint = sent["hint"]
    usable = hint.startswith("did you mean ") and hint.endswith("?")
    seen[sent["code"]]["usable" if usable else "other"] += 1
    seen[sent["code"]][result.get("outcome")] += 1

print("files that are not one JSON text:", skipped)
print("codes in the result:", len(codes), "| codes with a hint-level call:", len(seen))
usable = [code for code in seen if seen[code]["usable"]]
print("codes with at least one 'did you mean X?' hint:", len(usable))
for code in sorted(usable):
    row = codes.get(code, {})
    print(" ", code, dict(seen[code]), "items", row.get("items"), "B", row.get("B"), "C", row.get("C"), "D", row.get("D"))
print("codes that changed from B to C:", sorted(c for c, row in codes.items() if row["C"] != row["B"]))
print("codes that changed from C to D:", sorted(c for c, row in codes.items() if row["D"] != row["C"]))
