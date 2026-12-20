# Research: Studio weekly-only usage (MG-3770)

## R1: Where to fix

- Decision: give writeUsage the reported flag instead of having the view write its own JSON.
- Rationale: one writer of usage.json keeps the runner and the view in step; the default keeps every caller
  byte-identical (AC-2).
- Alternatives: a second writer in the view (rejected: two formats for one file).

## R2: Reading back

- Decision: typedInReading sets fiveHourReported false and fiveHourPercent 0 when five_hour_reported is false; anything
  else reads as before (a null five-hour figure gives -1, invalid).
- Rationale: matches the reader's in-memory weekly-only reading (MG-3769), so validateUsageReading and the guard
  need no change.
