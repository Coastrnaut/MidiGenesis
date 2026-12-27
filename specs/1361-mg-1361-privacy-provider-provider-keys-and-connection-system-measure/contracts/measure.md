# Contracts: MG-1361

## offline-probe (mg_repo_check)
- `offline-probe child brief MS`: helper; one loopback connection held MS ms; exit 0.
- `offline-probe selftest`: adds the brief-20 case; prints `brief 20 ms caught` in its OK line.
- `offline-probe selftest-brief N`: prints `offline_probe brief: K/N caught`; exit 0 only when K == N.
- `offline-probe watch --sample-period-ms N` (test option, default 5; used only by the coarse-observer test).
- Every report gains `max_gap_ms`; a clean run with `max_gap_ms > 10` is `observer_too_coarse`, exit 2.

## Derived parameters
- Claude `timeout_seconds` note: "60 s plus the output limit at an assumed 30 tokens per second (120 to 600 s)".

## Capability check (Qt support)
- `checkLocalCapabilities(...)` as in plan Design C; codes `capability.not_approved`; results per data-model.
- Never called for a remote provider kind (returns declared).
