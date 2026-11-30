# Data model: MG-289

- **Workload** `{name, description, prepare(repo) (untimed), run() -> {hash, notes}}`. Names: `idle`, `compose_reference`, `compose_short`, `mgl_compile_reference`, `mgl_compile_corpus_song`, `metrics_baseline_reference`, `metrics_registry_reference`, `evolve_small`, `midi_roundtrip_reference`, `regression_library_hand_cases`.
- **Result line** (child stdout): `RESULT workload=<n> warmup=<w> n=<n> min_ms= p50_ms= p95_ms= max_ms= mean_ms= notes= hash= peak_ws_bytes= peak_private_bytes=`.
- **Baseline JSON** `{schema:"mg.perf.baseline.v1", version:1, date, revision, load_note, machine:{cpu, logical_processors, memory_bytes, os}, build:{compiler, msc_full_ver, config}, cost:{provider_calls:0, tokens:0, money:0, note}, not_measured:[{workload, reason}], workloads:{<name>:{warmup, n, min_ms, p50_ms, p95_ms, max_ms, mean_ms, notes, notes_per_s, hash, peak_ws_bytes, peak_private_bytes}}}`. Never overwritten.
- **Tier** `{name: ceiling|tight, warmup, reps, timeMul, timeAddMs, p95Mul?, p95AddMs?, memMul, memAddBytes}`.
