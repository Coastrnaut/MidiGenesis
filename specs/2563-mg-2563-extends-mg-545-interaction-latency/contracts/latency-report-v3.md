# Contract: interaction latency report v3 and its checker

Writer: `interaction_latency_bench --out FILE [--runs R] [--clicks N] [--drags D] [--cases a,b] [--backends software,accelerated]`; exit 0 ok, 1 an effect check failed, 2 usage, 3 FILE exists (unchanged codes).
Checker: `mg_repo_check interaction-latency --file FILE [--smoke]`, accepts v1, v2 (old rules) and v3 (data-model.md rules). Prints "interaction-latency: OK" or names the failing row.
Self-test fixtures: `interaction_latency_v3_valid.json`, `_v3_missing_zoom.json`, `_v3_verdict_on_durable.json`, `_v3_merged_commit.json`, `_v3_backend_missing.json`, `_v3_parity_mismatch.json`.
