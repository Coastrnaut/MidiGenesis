# Data model: MG-544 Frame budget

Report `mg.frame.budget.v1`: `metadata` (cpu, logical_processors, physical_memory_bytes, os, compiler, qt,
build_config, platform, timestamp_utc, load_before, load_after, loaded_host, gl_renderer, gl_vendor, gl_version,
software_gl, remote_session, frames, runs), `targets_ms` [16.7, 33.0], `rows[]`.

Row: `case` (song160|notes100k|notes1m), `gesture` (scroll|zoom|overlay), `path` (raster|accelerated), `frames`
(frames per run for this row: notes1m 24, others 240 by default), `status`
(measured|not_available), `runs[]` of {p50_ms, p95_ms, max_ms} (exactly `metadata.runs` entries when measured),
`p95_median_ms`, `p95_spread_ms` (max - min of run p95), `meets_16_7` and `meets_33` (p95_median_ms <= target),
`overlay_batches` (frame 0), `digest` (frame-0 draw list hash). Rules: 0 <= p50 <= p95 <= max per run; not_available
rows carry no runs and no labels.
