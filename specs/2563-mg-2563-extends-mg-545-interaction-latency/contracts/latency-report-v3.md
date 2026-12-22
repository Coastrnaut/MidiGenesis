# Contract: interaction latency report v3 and its checker

Writer: `interaction_latency_bench --out FILE [--runs R] [--clicks N] [--drags D] [--cases a,b] [--plant-parity-offset PX] (test-only: shifts the probes on the accelerated or, offscreen, a second software surface by PX pixels so parity must fail; never used in an evidence run)`; exit 0 ok, 1 an effect check failed, 2 usage, 3 FILE exists (unchanged codes).
Checker: `mg_repo_check interaction-latency --root ROOT FILE [--smoke]` (and `--selftest <fixtures dir>`, registered as `perf.interaction_latency_checker` in tests/repo_check/batches/r6-276.cmake; its PASS line "selftest OK cases=18" becomes cases=24 with the six v3 fixtures), accepts v1, v2 (old rules) and v3 (data-model.md rules). Names the failing row on refusal.
Self-test fixtures: `interaction_latency_v3_valid.json`, `_v3_missing_zoom.json`, `_v3_verdict_on_durable.json`, `_v3_merged_commit.json`, `_v3_backend_missing.json`, `_v3_parity_mismatch.json`.
