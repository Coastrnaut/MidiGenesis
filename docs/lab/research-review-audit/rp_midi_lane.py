"""RP-411: counts of the MIDI-lane batches M0 to M4 and of study T2, from the stored result.json files. Standard library only.

  python -I rp_midi_lane.py MIDIGENESIS_OUT T2_ANALYSIS_JSON

Reads process fields only: status, stop reason, token counts and cost. No song, plan or brief text is read or printed.
"""
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path
from statistics import mean

BATCHES = ["M0", "M1", *[f"M1c-{i}" for i in range(1, 11)], "M2", "M3", "M4"]


def outcome(result):
    if result["final"].get("committed"):
        return "song"
    if result["plan"]["status"] == "refused":
        return "plan refused"
    plan_call = result["wire"]["results"][0]
    if result["plan"]["status"] == "provider_failed" and plan_call["stop_reason"] == "max_tokens" and plan_call["output_tokens"] == 8192:
        return "plan stopped at 8192 tokens"
    return "other"


def batches(midi):
    table, stops, cost, settings = defaultdict(Counter), Counter(), Counter(), Counter()
    for batch in BATCHES:
        for file in sorted((midi / batch).glob("*/result.json")):
            result = json.loads(file.read_text(encoding="utf-8"))
            if "plan" not in result or file.parent.name.startswith("dry-"):
                continue  # dry runs and the preflight send nothing
            kind = outcome(result)
            table[batch.split("-")[0]][kind] += 1
            cost[kind] += result["wire"]["charged_usd_this_run"]
            settings[result["model"], result["effort"], result["max_tokens"], result["mock"]] += 1
            if kind.startswith("plan stopped"):
                stops[file.parent.name.rsplit("-s", 1)[0]] += 1
    total = sum(table.values(), Counter())
    for batch, counts in table.items():
        print(batch, sum(counts.values()), dict(counts))
    print("all", sum(total.values()), dict(total))
    print("settings", dict(settings))
    print("stops by brief", stops.most_common())
    print("charged USD", {k: round(v, 6) for k, v in cost.items()}, "sum", round(sum(cost.values()), 6))


def t2(analysis):
    """Recomputes the point estimates from the rows of the stored analysis (6 complete blocks of 4 songs)."""
    blocks = defaultdict(dict)
    for row in analysis["rows"]:
        if row["song"]:
            blocks[row["block"]][tuple(row["cell"])] = row["song"]
    full = {b: cells for b, cells in blocks.items() if len(cells) == 4}

    def effect(field, plus, minus):
        use = [c for c in full.values() if all(c[k][field] is not None for k in c)]
        return len(use), mean(mean(c[k][field] for k in plus) - mean(c[k][field] for k in minus) for c in use)

    short, long_ = [(400, 4), (400, 8)], [(1500, 4), (1500, 8)]
    four, eight = [(400, 4), (1500, 4)], [(400, 8), (1500, 8)]
    print("T2 rows with a song record", sum(map(len, blocks.values())), "complete blocks", sorted(full))
    print("tokens effect on f (400 minus 1500): blocks, estimate", effect("f", short, long_))
    print("turns effect on h (4 minus 8): blocks, estimate", effect("h", four, eight))
    print("turns effect on approvals (8 minus 4): blocks, estimate", effect("approved", eight, four))
    print("songs committed", {c: sum(b[c]["committed"] for b in full.values()) for c in short + long_})


if __name__ == "__main__":
    batches(Path(sys.argv[1]) / "midi")
    t2(json.loads(Path(sys.argv[2]).read_text(encoding="utf-8")))
