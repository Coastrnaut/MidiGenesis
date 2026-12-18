# Research: MG-3612 · F05 independent source review

## R1. Split
- Decision: two first-review slices (130 and 162 IDs) by family, one independent second reviewer.
- Rationale: parallel reading with families kept whole, so shared helpers are read once per slice.
- Alternatives considered: one reader for all 292 (rejected: slower, no independence between slices).

## R2. Sampling before scaling
- Decision: time a stratified sample of 18 IDs (mature, stateful, overlapping, adapter-reached) in slice A and a
  similar sample in slice B, then re-estimate.
- Rationale: takeover F05 text; avoids committing to an unmeasured 36-72 h estimate.

## R3. Dispositions
- Decision: four values: confirmed, confirmed-with-notes, defect, claim-overstated.
- Rationale: separates code faults from text faults; notes carry assumptions (for example 480 PPQ).

## R4. Defect handling
- Decision: first declare each defect as an exception with its reproducer (F09); then fix all 14 with regression
  cases and empty the exception list.
- Rationale: a known throw or undefined read must not be silently skipped; fixes are limited to inputs that failed,
  so fixtures stay byte-identical.
- Alternatives considered: leave defects as permanent exceptions (rejected after the owner's instruction to implement
  all items).

## R5. Independence
- Decision: reviewers are agents that did not write the generators; the second reviewer wrote neither slice.
