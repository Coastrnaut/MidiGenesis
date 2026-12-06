# Data model: MG-719

- **Bench report** `mg.bench.v1`: schema, grid (smoke|full), bars[], tracks[], warmup, iterations, invocation (1-based),
  invocations (count of reports summarised), seed, host {cpu, logical_processors, ram_bytes, os}, build {compiler,
  build_type, preset, fp_mode, engine_version, source_commit}, comparable (bool), load {recorded false, note},
  peak_working_set_bytes, cells[], engines[], summary (when invocations > 1), outcome (ok|stage_failed),
  failed_stages[], warnings[].
- **Cell**: bars, tracks, notes, stages {name: Stage timing}.
- **Stage timing**: ok, samples, median_ms, p95_ms, ci_low_ms, ci_high_ms, error? (code when not ok).
- **Engine row**: id, ok, samples, median_ms, p95_ms, ci_low_ms, ci_high_ms, error?.
- **Summary**: cells [{bars, tracks, stages {name: {median_ms, min_ms, max_ms, invocations}}}], engines [{id, median_ms,
  min_ms, max_ms, invocations}].
- Validation: samples >= 2; warmup 0..10; iterations 2..100; build_type Debug (or anything but Release) =>
  comparable false and a warning; no string value contains a path.
