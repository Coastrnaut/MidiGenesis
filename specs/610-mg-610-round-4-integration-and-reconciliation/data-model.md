# Data model: MG-610

## Round4Summary (key `round4` in `docs/release/final-reconciliation.json`)

| Field | Type | Rule |
|---|---|---|
| ids | string | `MG-582..MG-<last>`; last = 610 + recorded amendments (611) |
| count | int | number of Round 4 ledger records (30 with MG-611) |
| states | map state->int | from the ledger |
| passed | int | records in state pass |
| open | list of {id, name, state} | every Round 4 record not in state pass |
| result | `complete` / `incomplete` / `fail` | fail on any integrity error in the Round 4 span; complete when open is empty |
| real_subgates | list of {id, scope, state, note} | every Round 4 record that defines a real sub-gate |
| owner_pending | int | real_subgates with state pending or blocked |
| owner_checks | list of OwnerCheck | the ten checks below, in fixed order |
| release_hold | string | the OD-4 hold text |

## OwnerCheck

| Field | Type | Rule |
|---|---|---|
| key | string | NR-R4, HC-R4, AX-R4, SCREENSHOT-REVIEW, LISTENING, MIDI-DEVICE, GPU-CONSOLE, CLEAN-VM, POWER-CUT, ABLETON-IMPORT |
| title | string | human-readable |
| ids | list of MG IDs | mapped ledger sub-gates (may be empty) |
| source | string | repository document describing the procedure |
| state | `pass` / `owner-pending` | pass only when ids is non-empty and every mapped sub-gate is pass or not_applicable with a note |

Validation: an OwnerCheck ID missing from the ledger raises R13 (integrity error, result fail).

## Readiness area `round4`

Same shape as the existing areas (`key`, `title`, `status`, `features`, `passed`, `pending`, `failed`, `holds`,
`findings`, `owner_pending`, `context`); present only when the ledger declares `round4`.
