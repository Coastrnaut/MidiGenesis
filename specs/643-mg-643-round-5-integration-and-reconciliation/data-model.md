# Data model: MG-643

## Round 5 handoff row (docs/lab/engineering/rounds/round5/handoff.md, "## Round 5 features" table)

| Field | Rule |
|---|---|
| ID | `MG-612`..`MG-643`, each exactly once; no other ID in the first column |
| Name | free text (the plan name) |
| Status | one of `pass`, `merged, record pending`, `pending merge`, `owner hold`, `blocked`, `in progress` |
| Summary | free text; for `pending merge` rows no result is claimed |

Status rules against the ledger record `f` and the tree:

- `pass` requires `f.state == "pass"` and the spec directory.
- `merged, record pending` and `owner hold` (when merged) require the spec directory.
- `f.state in {blocked, failed}` requires status `blocked` or `owner hold`.
- `f.state == "pass"` with another status: information line (stale).
- `pending merge` with the spec directory present: information line (merged since).

## Round 5 summary (final reconciliation JSON key `round5`)

`ids`, `count`, `states`, `passed`, `open[] {id,name,state}`, `result` (fail/incomplete/complete),
`real_subgates[] {id,scope,state,note}`, `owner_pending`, `owner_checks[] {key,title,ids,source,state}`,
`release_hold`. Same shape as `round4`.

## Owner check (ROUND5_OWNER_CHECKS)

`(key, title, mapped ledger IDs, procedure path)`; state `pass` only when at least one ID is mapped and every mapped
sub-gate is `pass` or `not_applicable` with a note; else `owner-pending`. A mapped ID missing from the ledger is R13.
