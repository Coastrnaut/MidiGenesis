# Data model: E06

- **Case** (cases.json `cases[]`): `case` ("E06-NNNN"), `song` (main-NN), `principal` (cli | mcp), `condition`
  (adjacent | disjoint | overlapping | rt_c07_2), `locks` (on | off), `kind` (edit kind), `rank` (0..2^31), `expected`
  (commit | refuse). cases.json: `{schema: midigenesis.r6.e06_cases.v1, seed: 20261203, sizes, cases}`.
- **Pair result** (cases-result.json): case fields plus `status` (observed | not_observed: reason | excluded:...),
  `committed` (bool | null), `error_code`, `refusal` (null | lock_scope | stale | other), `concurrent_present`,
  `own_present`, `locked_intact`, `semantic_flags` (int), `lock` ({track, start_bar, end_bar}), `note` (edited id).
- **Result** (result.md via the runner): outcome; primary {metric, estimate, k, n, interval, interval_method,
  p_raw, test, p0, support_raw, mde}; secondary {...}; secondaries [{id, k, n, estimate, interval, p_raw}]; coverage.
- State: a pair is observed only when import, lock (locks on), concurrent change and the case call all ran without a
  technical failure and the final snapshot was read.
