# Data model: RP-198

## Case row (`q10-cases.md`)

| Field | Rule |
|---|---|
| id | `Q10-Bnn` (b85r6), `Q10-R7-na` (R7 variant), `Q10-Xnn` (b108 and added) |
| arm | GEN, P+ or both |
| construction | exact enough that the class follows from the rule |
| decisive origin/status | origin or `unattributed` of the note(s) that decide the verdict; "-" for record-only failures |
| Q10 | 1 or 0 |
| cause | none (Q10 = 1), model, instrument, ambiguous |
| flags | product defect, instrument flag beside a model cause |

## Pilot report case

Dry-run per-arm table (initiated cells, model, instrument, ambiguous); expected go/no-go on this criterion.

## Checker report (engineering, MG-1149)

`q10-classifier-report.json`: per fixture the NE5' verdict, origin per note, Q10 and cause; compared row by row.
