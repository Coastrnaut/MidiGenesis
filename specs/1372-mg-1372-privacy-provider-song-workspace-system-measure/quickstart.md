# Quickstart: Unreported token usage counted at its limit (MG-1372)

Scripted providers only; nothing is sent.

1. Build: `cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests` (agent slot, through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^backlog\.cap_0086\.ac01_measure_unreported_token_usage_limit$"`
   Expected output line: `unreported_usage_check: OK`.
3. What the test shows (see contracts/usage-measure.md):
   - two roles, one unreported call each with limit 1024 -> session `usage` has `unreported_calls` 2,
     `output_tokens_bound` 2048, `output_tokens_observed` null, `output_tokens` 0;
   - one reported (300) plus one unreported (1024) -> bound 1324, observed null, `output_tokens` 300;
   - all reported (300 + 200) -> no added keys, `output_tokens` 500 (record identical to today's);
   - `compareUsage` on reported 300 / bound 1324 with 300, 900, 1324, 1500, 200 and none -> agrees, agrees, agrees,
     above_bound, below_reported, not_available;
   - the planted record (observed 2048, reported true, 2 unreported) -> `bound_as_actual`.
4. Regression: the targeted regex in tasks.md (session tests) still passes unchanged.
