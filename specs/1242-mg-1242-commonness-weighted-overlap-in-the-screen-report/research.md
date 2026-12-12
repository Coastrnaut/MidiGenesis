# Research: commonness-weighted overlap

## R1 Weight
- Decision: smoothed inverse document frequency `w = 1 + ln((N + 1) / (df + 1))` (Sparck Jones 1972, "A statistical
  interpretation of term specificity", J. Documentation 28(1)).
- Rationale: every weight is at least 1 (an n-gram found in every piece) and grows for rare n-grams; with N = 0 there
  is no weighting at all (FR-004 absent), so no division by zero or silent equality.
- Alternatives: plain idf `ln(N/df)` (zero weight for n-grams in every piece, undefined for df = 0) rejected; learned
  weights rejected (no training in scope).

## R2 Document unit
- Decision: one background piece = one document; its n-grams are the union over its screened lines.

## R3 Outcome
- Decision: informational only; outcome unchanged (E04 calibrates the unweighted share).

## R4 Fixtures
- Decision: background pieces are synthetic MGL/JSON songs written for the test (scale runs in different keys and
  rhythms around unrelated material); no corpus is copied.
