# Contract: `evidence.py claims`

## `python -I scripts/experiments/evidence.py claims holm [--root DIR] [--out DIR]`

- Reads: DIR/docs/lab/round6/experiments-r6.md, DIR/docs/lab/engineering/rounds/round6/results/E-NN/{result,manifest}.json,
  DIR/docs/lab/engineering/rounds/round6/claim-table-rules.md, DIR/scripts/experiments/frozen.json.
- Writes: OUT/family-table.json (default OUT = DIR/docs/lab/engineering/rounds/round6/evidence-release).
- Stdout: one JSON object `{"outcome": "family_table_written", "families": N, "round_level_m": M, "path": <relative>}`.

## `python -I scripts/experiments/evidence.py claims table [--root DIR] [--out DIR]`

- Reads: OUT/family-table.json, DIR/docs/lab/round6/inventory.md, the rules file and frozen.json.
- Writes: OUT/claim-table.json and OUT/claim-table.md.
- Stdout: `{"outcome": "claim_table_written", "reasons": N, "round_level": {"count": C, "threshold": 6, "met": bool}}`.

## Exit codes (R6-061)

| Code | When |
|---|---|
| 0 | written; verdict in `outcome` |
| 2 | unknown subcommand or option |
| 3 | missing experiments file, inventory or (for `table`) family table |
| 5 | rules hash differs from frozen (message names claim-table-rules.md), rules or frozen.json missing, registry problem (e.g. result weight/family differs from the entry), family table rules hash differs from the rules file; nothing written |

Both commands never write under results/ or docs/lab/paper/ and contact no network.
