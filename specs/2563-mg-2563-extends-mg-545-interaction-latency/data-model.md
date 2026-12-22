# Data Model: report v3

- `schema`: "mg.interaction.latency.v3"; host metadata as v2.
- `rows[]`: `case`, `interaction`, `kind` (feedback | durable | core), `backend` (software | accelerated; rows that do not depend on the path say software), `samples`, `no_effect`, `runs[]` (p50, p95, max per run), `median_p95`, `spread`, `met` (feedback rows only, against 100 ms).
- `backends[]`: `backend`, `measured` (bool), `reason` (BackendDecision.reason), `text`.
- `parity`: `probes`, `matches`, `backends_compared` (list), `first_mismatch` (null or {x, y, hits{backend: note id | null}}); `reference: core_hit_test` is always compared; a second backend is compared when measured, otherwise `backend_pair: not compared` with the reason.
Validation: zoom row present per case; every edit has commit (feedback) and durable_flush (durable); no `met` on durable/core rows; each measured backend has undock and redock rows; parity matches == probes when compared.
