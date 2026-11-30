# Research: MG-289 Performance profiling

## Decision 1: median as budget statistic, nearest-rank percentiles
- **Decision**: budgets on p50 (and p95 in the tight tier); nearest-rank definition.
- **Rationale**: the median is insensitive to a few slow repetitions caused by concurrent builds; nearest rank always returns an observed sample (no interpolation), reproducible by hand.
- **Alternatives**: mean (sensitive to outliers), minimum (hides real regressions in allocation-heavy paths), interpolated percentiles (not an observed value).

## Decision 2: one child process per workload
- **Decision**: the profiler re-launches itself per workload; the child's peak working set / peak private bytes are reported.
- **Rationale**: Windows exposes process-wide peaks only; isolation gives per-workload peaks. The `idle` workload records the fixed start-up footprint.

## Decision 3: two tiers
- **Decision**: generous ceilings in the default gate (detect order-of-magnitude regressions and hangs, never load noise); tight tier opt-in and Release-only.
- **Rationale**: up to eight agents build and test concurrently; tight wall-time budgets in the default gate would be flaky.

## Decision 4: determinism check inside the profiler
- **Decision**: every repetition's output hash must match; otherwise the measurement is rejected.
- **Rationale**: timing a non-deterministic path would compare different work.

## Decision 5: scope honesty
- Provider orchestration (Claude/compatible HTTPS, MCP tool loop) is not part of mg_core and needs consent, credentials and spend; A6000 local inference needs an approved installed model. Neither is measured; both are listed as not measured. Cost reported = provider calls 0, tokens 0, money 0 (offline paths, tool links no network code).

## Sources
- No new external source (offline session; `feature_map` records MG-289 as needing none). Wall-clock repetition with warm-up and median reporting is standard benchmarking practice; no claim is attributed to literature.
