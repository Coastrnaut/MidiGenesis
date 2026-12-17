# Contract: experiment audibility guard (MG-3627)

## Inputs
- Plan keys `audibility` and `keymap` (see data-model.md). Malformed bindings refused: "audibility needs a pinned setup and a receipts folder (local only)", "keymap needs a pinned path and sha256 and an optional report_only flag", stale setup "missing, stale or oversized input".

## Product command used (MG-3608, unchanged)
`midigenesis_studio_core studio audibility check CHILD.mid --parent PARENT.mid --setup SETUP.json --receipts DIR --json`
-> `result` {outcome ok|refused, new_low_notes, proven, refused, cells, invalid_receipts, notes[{track, tick, key, velocity, parent_min, cell_id, status proven|refused, reason?}]}.
Per-cell reasons include "no receipt for this cell", "no passing receipt (<verdict>)", "receipts disagree for this cell",
"receipt only on a different template / kit/FX state / REAPER version".

## Outputs
Per shortlisted row: `audibility` record; with keymap also `silent` and `silent_new`. `shortlist` keeps only rows with outcome ok; `recommendation` is the first of them.

## Readers
The independent acceptance tool reads these records (reader only).

Test: CTest `core.experiment_audibility_guard`.
