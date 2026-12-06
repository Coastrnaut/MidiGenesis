# Research: E42

- Decision: reuse the MG-716 harness helpers (`validity.plan_fields`, `validity.compare`) and its studio argv, but
  route every call through `ctx.studio`. Rationale: one comparison rule for R6-142 and E42; the runner records every
  call (attempts.jsonl). Alternative: call `validity.robust_run` (spawns processes outside the runner's record;
  rejected).
- Decision: brief-cluster bootstrap = stats.cluster_bootstrap_ci (two-stage: briefs, then pairs in each drawn brief),
  validated parity with the C++ helper; statistic = mean of drawn pair values (briefs have 10 pairs each, so this
  equals the mean of brief means up to exclusions).
- Decision: threshold rule `support`/`null`/`contrary` from the support predicate and falsifier (clarification Q4).
- Decision: mock check on main-01 only (2 texts). Rationale: a pipeline check of labelling, not a measurement.
