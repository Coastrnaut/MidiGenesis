# Research: MG-3702 official CHART reading

## R1. Where the CHART is compared with the goal
- **Decision**: Only accept.py's verdict() compares the CHART with the goal. It produces the cause "CHART ... is not
  above 0.90" and the witness margin "goal". The batch reuses verdict() for its strict section. Both comparisons
  switch to the official CHART.
- **Rationale**: These are the only outputs in the repository that decide a crossing. Music's private aggregate reads
  the verdicts.
- **Alternatives**: Change the product scorer (`suggest` above_goal or chart score). Rejected: FR-008 requires
  byte-identical scores, and the decision is an acceptance reading, not a new score.

## R2. Where w and the values come from
- **Decision**: From the scorer's own `chart.terms["expression.velocity_range"]` record ({value, weight,
  contribution}), on the step's and on O's suggest document. w is the step document's weight. O's value is O's
  document's value.
- **Rationale**: These are research's inputs (velterm.py reads `chart.terms` value and weight). No recomputation.
- **Alternatives**: Read `chart.known`, which has values but no weight. Rejected: a profile's weight must not be
  guessed.

## R3. Linearity
- **Decision**: chart_official = chart - w*(vr_step - vr_eff). This assumes CHART = sum of weight*value over the known
  terms, which the term records show (contribution = weight*value).
- **Rationale**: This is research's formula. The real-case check reproduces their numbers to 1e-6.

## R4. Goal comparator
- **Decision**: Keep strictly above 0.90, unrounded, as in score_audit.above_goal and accept.py today.
- **Rationale**: Research said "the reading changes only the composite compared with 90". Their ">= 90.0" differs only
  at exact equality. This is a reversible lead decision, reported.

## R5. Rules stamp
- **Decision**: The stamp string is unchanged. A rule_hashes row, VRO_242, is added.
- **Rationale**: The product compares the stamp exactly (src/analysis/chart_headroom.cpp kStamp,
  experiment_controller kRulesStamp, factory binding-check), and FR-008 keeps the product unchanged. See spec
  Clarifications.

## R6. Absent term
- **Decision**: If the term record, or its weight, is missing on the step or on O, then official = raw, status is
  "velocity_range absent", and cap05 = raw.
- **Rationale**: This is research item 4 (industrial-v2 has no term).

## R7. Real-case check
- **Decision**: A local script in the session scratchpad (never committed) re-scores research's 13 steps and their Os
  with scorer-f19 (sha256 57375d3d...). It checks the CHART and term values against scores.json (sha256
  0a420b4c...) to 1e-6, then applies accept.official_reading.
- **Expected**: official 0/13; cap05 5 (076-s008, 103-s006, 137-s025, 169-s004, 163-s008).
- **What is committed**: the data hash and the counts only, in tasks.md.
