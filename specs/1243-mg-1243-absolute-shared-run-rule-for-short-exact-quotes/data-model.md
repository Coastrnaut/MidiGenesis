# Data Model: absolute shared-run rule

## run_rule (report, always)
`{min_notes: 6, min_beats: 8, exact: "<definition>", version: "mg-1243/1"}`

## Match additions (every match)
- `shared_run`: `{notes: int, beats: number}`; notes 0 and beats 0 when no step is shared; beats = (end of last note -
  onset of first note) of the run on the reference line, in quarters, 6 decimals.
- `run_hit`: notes >= 6 and beats >= 8.

## Rows
A match row exists when overlap > 0 (MG-669 rows, unchanged) or run_hit is true (a row with overlap 0).

## Outcome
`hit` when max_overlap >= threshold or any run_hit; else `clear`; `not_screened` with no sources.
