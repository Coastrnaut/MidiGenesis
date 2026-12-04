# Research: Per-metric validity record (MG-646, R6-006)

No NEEDS CLARIFICATION remained after the R6-006 clarifications. Decisions:

## D1 Status sources
- Decision: only docs/lab/paper/experiments.md X6 and docs/lab/paper/deviations.md items 5 and 10.
- Rationale: clarification Q1; X6 states "5 of 5 testable pitch metrics passed; 2 misassigned; 1 not measurable".
- Alternatives: MG-287 harness results directly (rejected: Q1 limits sources to the paper); literature search
  (rejected: Q1, no new search).

## D2 The five checked metrics
- Decision: melody.phrase_development, melody.leap_recovery, harmony.chord_tone_ratio, melody.stepwise_ratio,
  melody.motif_recurrence (X6 table, "known-groups pass: yes").
- interval_entropy and accent_alignment were misassigned in X6 and gap_fill was not measurable: `unchecked` with the X6
  result as a failure mode.

## D3 literature-only
- Decision: assigned to no metric in this feature.
- Rationale: registry `source` statements (MG-275) cite vocabulary and inspiration for implementations, not validation
  of the construct; promoting them would invent status. The value exists so R6-147 can use it with a cited reference.

## D4 Where the card is exported and rendered from
- Decision: additive `card` object in docs/metrics/metric-registry.json; the Python generator renders from that export.
- Rationale: the export is already byte-checked against the registry by `core.metric_baseline`, so the governance test
  is build-independent (runs in the Release suite like other governance checks) while the chain registry -> export ->
  table stays enforced.
- Alternatives: a new metric_tool command that writes the table (rejected: the plan asks for a `python -I` generator;
  governance tests must not need a built binary).

## D5 Construct text
- Decision: `estimates: <direction>` from the registry.
- Rationale: direction already states the measured property ("more X", never better); no new claim.
