# Contract: `groove_baseline` block (`mg.groove_baseline/1`)

`studio analyze --all --json` -> `result.groove_baseline`. Without `--all` the block is absent.

```json
{"schema": "mg.groove_baseline/1", "null_model": "shuffled pairing: ...", "shuffles": 200, "seed": 20261212,
 "descriptors": [{"id": "groove.kick_bass_alignment", "value": 1.0, "raw": 1.0, "direction": "...",
   "shuffled_baseline": {"mean": 0.25, "low": 0.1, "high": 0.4, "share_at_or_above": 0.0, "draws_counted": 200},
   "reference": {"style": "house", "low": 0.6, "high": 1.0, "fit": "within", "basis": "..."}}],
 "note": "coordination between parts against chance, not groove quality"}
```

- `value`, `raw`: null when unknown, with `value_reason`.
- `shuffled_baseline`: null with `baseline_reason` when the value is unknown, the song has fewer than two parts, or no draw
  gave a value. `low` and `high` are the 2.5% and 97.5% points of the draws.
- `reference`: null with `reference_note` when no style is declared or the style has no range for the descriptor.
- The numbers above show the shape only.
