# Research: MG-3379

## R1. Reason codes from the existing explanations
- Decision: map the fixed explanation strings to codes in one table, and fail the check on any unlisted text.
- Rationale: no metric computation changes, so CHART meaning and stored values are safe. The check program keeps the table
  complete as metrics evolve.
- Alternative: a code field in MetricResult and MetricValue. That touches every metric and every writer, and changes the
  structs that many readers copy. It is deferred.

## R2. Eligible counts
- Decision: a separate count pass with one count kind per metric, for the baseline and interval families only.
- Consistency guard: for every fixture and every counted metric, eligible == 0 implies unknown. A count of 0 next to a measured
  value fails the check (planted fault `count-mismatch`).

## R3. Key evidence
- Decision: `estimateKeyWith` with KeyMode::NotesOnly, the same as the adherence key verdict (clarification 1).

## R4. Overlap
- Decision: null plus an `overlap` block. Album duplicates read null as "not measured". The MCP schema's outcome enum
  already excludes not_screened, so its numeric `max_overlap` stays valid.

## R5. Ruling needed
- `melody.phrase_development` unknown when there is no lead track: a change in meaning, so a new `@2` metric under the CHART
  rule. It needs a research or owner ruling, and is not part of this feature.
