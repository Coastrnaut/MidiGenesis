# Data Model: MG-1085

## Retired row (`tests/evidence/entries/crosswalk/retired.tsv`)
Columns `entry path sha256 historical_commit frozen_sha256 state`; state `removed` or `kept-registration`. Rules: one
row per file of a retired id; `historical_commit` is 40 hex digits; `sha256` equals the bytes at
`historical_commit:path`; `frozen_sha256` equals the id's value in `scripts/experiments/frozen.json`.

## Migrated operation
`op_id/version`, `source_entry`, `parity_fixture`, `parity_source` (path and commit), `redesign_note` (or `-`),
`research_approval` (for a redesign).

## Recovery run
`run_id`, `kill_point` (`after-send-before-record`, `after-record-before-terminal`), `sent_ids`, `received_ids`;
rule: each id received exactly once.
