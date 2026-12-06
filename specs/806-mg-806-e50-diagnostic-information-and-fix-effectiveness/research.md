# Research: MG-806 (E50)

## R1 Item source
- Decision: registry examples (`studio mgl diagnostics --explain`, `example_kind` plan, `\xNN` escapes decoded) plus
  the example's non-header lines appended to each R6-004 song; kept when the first error is the seeded code.
- Rationale: the R6-169 seed table is C++ only (src/mgl/diagnostic_census.cpp) with no CLI exporter; the registry
  example is the product's own seeded instance of each code. Measured 2026-12-06: 219 codes, 174 errors, 93 plan
  examples, 83 reachable bare, 51 re-seeded into main-01.
- Alternatives: a C++ exporter in tests (rejected: product/test code change outside the pre-build boundary).

## R2 Information levels
- Decision: `--info code|locator|hint|fix` = arms A..D. Measured: locator sends code, line, column, path; hint adds
  message and hint; fix adds the fixes.

## R3 Success and collateral
- Decision: success = `errors_after == 0`; collateral proxy = reply sha256 equal to the sha256 of the item text with
  the validate `--fixes` edits applied (byte offsets, applied back to front), for items with exactly one offered fix.
- Rationale: the repair reply text is not returned (only `reply_sha256`).

## R4 Interval
- Decision: `stats.cluster_bootstrap_ci(clusters=[item differences per code])`; the estimate is the mean of code means
  (`cluster_mean_t.mean`). With equal items per code they coincide; otherwise the difference is reported.

## R5 p keys
- Decision: `primary.p_raw` and `secondaries[i] = {id, p_raw, ...}` only; no nested `p_*` keys (freeze.result_p_problems).
