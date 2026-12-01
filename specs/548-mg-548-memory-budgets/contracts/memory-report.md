# Contract: memory report `mg.memory.budget.v1` (MG-548)

Top level: `schema`, `metadata` {cpu, logical_processors, physical_memory_bytes, os, compiler, qt, build_config,
timestamp_utc, load_before, load_after, loaded_host}, `rows`.

Row kinds per case (song160, notes100k, notes1m; `--record` requires all three):

| kind | fields |
|---|---|
| song_copy | notes, estimate_bytes, measured_bytes, factor (measured/estimate) |
| scene | measured_bytes |
| workspace_versions | versions, private_bytes (array, one per stored version), slope_bytes_per_version (least squares over the second half, reported), copy_bytes (song_copy measured), retained_growth_bytes (min second half - min first half), peak_growth_bytes, retained_ok (retained < second-half versions x copy_bytes / 10) |
| legacy_history_uncapped | edits, private_bytes (array), history_bytes |
| legacy_history_capped | edits, cap_bytes, history_bytes_max, cap_violations (0 required), growth_bytes |
| render_audio (song160 only) | seconds, buffer_bytes, bytes_per_minute, cache_cap_bytes, cache_refused (>=1 when cap < buffer) |

Bench exits 0 ok, 1 a check failed, 2 usage, 3 FILE exists.
