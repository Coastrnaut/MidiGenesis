# Data model: MG-545 Interaction latency

Report `mg.interaction.latency.v1`: `metadata` (cpu, logical_processors, physical_memory_bytes, os, compiler, qt,
build_config, platform, timestamp_utc, load_before, load_after, loaded_host, runs), `target_ms` 100, `rows[]`.
Row: `case` (song160|notes100k|notes1m), `interaction` (hit_test_core|click_select|drag_preview|commit|durable_flush),
`samples` per run (> 0), `runs[]` {p50_ms, p95_ms, max_ms} (exactly metadata.runs), `p95_median_ms`, `p95_spread_ms`,
`target_applies` (true only for click_select, drag_preview, commit), `meets_100` (present iff target_applies; equals
p95_median_ms <= 100), `effects_verified` (== samples x runs).
