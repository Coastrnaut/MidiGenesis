# Research: E63

## R1 Lower-side test
- Decision: within-set percentile bootstrap of the difference of prompt-level means; one-sided p = (count <= -0.15
  + 1) / (B + 1).
- Rationale: the entry names the bootstrap lower bound as both the analysis and the fallback; prompts are independent
  across sets, so resampling within each set keeps the design.
- Alternatives: Newcombe score TOST (tost_proportions) needs binary units, but prompt values are shares over seeds and
  attributes; a Welch t lower bound assumes normality on bounded values.

## R2 Reusing E57
- Decision: load scripts/experiments/e57/analysis.py by file path (importlib) and use `realised`, `derangement`,
  `key_miss`, `NEUTRAL`.
- Rationale: one scoring rule for E57 and E63 (the entry requires the same rule); the scripts hash the runner records
  covers both files.
- Alternatives: copying the helpers (two rules could drift); moving them into corpus.py (touches E57's frozen code
  path mid-round).

## R3 Sealed brief attributes
- Decision: convert brief_targets.v1 to the sidecar attribute shape; `stated_in_text: true` -> source `text`.
- Rationale: one judge for all three sets; hint-only fields excluded by the same rule.

## R4 Holdout access
- Decision: same contract as E43: folder parameter, default only after `holdout verify` reports `verified`.
- Rationale: the real holdout is never opened before the unseal; tests use the MG-776 stand-in layout.

## R5 MDE
- Decision: normal-theory MDE from observed prompt SDs (stats.power_tost is paired and two-sided).
- Rationale: the entry's power was computed for an independent two-set bootstrap lower bound (RP-175).
