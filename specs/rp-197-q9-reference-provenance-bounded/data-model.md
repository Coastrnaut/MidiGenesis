# Data model: RP-197

## Reference entry (row of `q9-reference-list.json`, produced by engineering)

| Field | Rule |
|---|---|
| path | repository path of the MIDI/MGL file |
| sha256 | of the file bytes |
| track_index | track of the file used as a reference track |
| role | role name of that track |
| build_sha | build that produced the file, or "none" for hand-written |
| producer | "hand-written" or a named generator that is in neither arm's frozen tool set |
| parameters | parameter record of the producer (empty for hand-written) |
| flagged | true iff the producer, handler digest or a replay match names a frozen arm tool; must be false for every row |

## Planted case (row of `q9-cases.md`)

| Field | Rule |
|---|---|
| id | `Q9-Cnn` |
| source | b85r6, R7 (b98 §1.8), r19-07, b108, or "branch" (added here) |
| branch | one of the 12 branches of spec FR-006 |
| construction | exact enough that the expected value follows from the rule |
| 9a, 9b, 9c | expected 1 (holds) or 0 (fails); "-" for record/list cases |
| Q9 primary | expected Q9 under the primary rule |
| Q9 fallback | expected Q9 under the uniform fallback (9c descriptive) |

## Fallback record (`q9-fallback-record.md`)

State: `open` (template) -> `primary` (Q9R PASS with hashes) or `fallback` (owner words, EST time). Never changes after
the first pilot send. Refused if scoped to some cells/arms, dated after a pilot send, or naming a third option.

## Q9R PASS record

Reviewer name/role (not the writer), EST date, rule and case sha256, calibration report sha256, enumeration bound
accepted (yes/no), independent recomputation result (agree on every case).
