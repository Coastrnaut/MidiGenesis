"""RP-591: two silent losses in the literature register, looked for once.
1. A link says "partial" or "optional" in "verdict_proposed", but it is counted as full support.
2. A link with a good review is not counted, only because its source address or file hash is missing.
Usage: python -I register_flags.py <docs/lab/paper folder>. Reads only. Exit 1 when the first kind is found."""
import json, sys
from pathlib import Path

paper = Path(sys.argv[1])
sys.stdout.reconfigure(encoding="utf-8")
register = json.loads((paper / "evidence-register.json").read_text(encoding="utf-8"))["links"]
counted = {(link["reason"], link["work_key"]) for link in register if link["counted"]}
downgrades = unheeded = 0
for number in range(1, 21):
    record = json.loads((paper / f"evidence/literature/C{number:02d}.json").read_text(encoding="utf-8"))
    for reason in record["reasons"]:
        for link in reason["links"]:
            proposed = str(link.get("verdict_proposed") or "").lower()
            if proposed.startswith(("partial", "optional", "contrary")):
                downgrades += 1
                key = (reason["id"], str(link["work_key"]).lower())
                hit = key in {(r, k.lower()) for r, k in counted}
                unheeded += hit
                print("STILL COUNTED" if hit else "not counted  ", *key, "|", proposed[:60])
missing = [link for link in register if not link["provenance_ok"] and link["access"] == "full_text"
           and str(link["review"].get("verdict")).lower() == "supports"]
for link in missing:
    print("source or hash missing:", link["reason"], link["work_key"])
print(f"{len(register)} links, {len(counted)} counted; {downgrades} proposed downgrades, {unheeded} still counted; "
      f"{len(missing)} good links not counted because the source or hash is missing")
sys.exit(1 if unheeded else 0)
