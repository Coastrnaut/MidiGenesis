# Data model: RP-200

## F0 row
| Field | Rule |
|---|---|
| # | 1-12 (counted) or 13 (MG-1096, not counted) |
| Sub-check | name as in b103 §4.3 |
| Rule text | research-owned sentence; cites source file, section, commit |
| Expected value | literal check: file/field, comparator, value |
| Predecessors | MG ids from the ledger entry |
| Reported state | FAIL or BLOCKED-UNKNOWN verbatim from b103 §4.3 (row 13: FAIL) |
| Receipt | path, commit, sha256; empty until the lead commits one |
| Reviewer role | from §25 group (research.md R4) |
| Reviewer | session/person id; must differ from receipt writer and table writer |
| Verdict | OPEN (default), PASS, FAIL |
| Missing piece | required when OPEN: receipt absent / hash mismatch / binary mismatch / owner action / non-writer reviewer absent |
| Date | EST date of the last verdict change |

## State transitions
OPEN -> PASS or FAIL (non-writer only, receipt present, hash verified). PASS/FAIL -> OPEN only by a dated note when the
expected value changes (design lock) or the receipt is superseded.

## Counts line
`PASS a / FAIL b / OPEN c of 12; row 13: <verdict>` with a + b + c = 12.

## Handoff entry
Predecessor id -> rows, receipt to deliver, expected value, reviewer role.
