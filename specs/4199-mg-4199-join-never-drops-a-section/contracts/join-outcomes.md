# Contract: outcomes of a join (MG-4199)

The questions are asked in this order. The first that fits decides.

| # | The last reply, or the seam | Outcome |
|---|---|---|
| 0 | the earlier replies hold a `CHART` line and no `SONG` line | rows 1 to 4 do not apply |
| 1 | the last begins with `SONG` (or `CHART` above it) and ends with `END OF SONG` | taken alone, rule `last_alone` (MG-3912) |
| 2 | as 1, but without `END OF SONG` | held |
| 3 | the last begins with the first line of the whole answer, holds `SONG` and ends with `END OF SONG` | taken alone, rule `restart` |
| 4 | as 3, but not a whole song | held |
| 5 | a `SECTION` line is among the lines that come again | held; the note names the line |
| 6 | other lines come again | MG-3912 FR-028 |

Repeated text of fewer than 12 characters in all is no repeat and fits neither row 5 nor row 6.

Rows 1 and 2 exist only for runs with `allow_continuation`. Rows 3 to 6 hold for every run.

Text of a hold by row 5: `"<the section line, at most 60 characters>" comes again; it can be the same section played a second time`.

Every hold has the code `factory.seam_unresolved`. `factory accept-join` shows the seams and lets a person accept the texts exactly as they came.
