# Contract: `rhythm.cross_track_beat_sync`, `rhythm.cross_track_beat_dispersion`

Surfaces: `evaluate.metrics` (MCP; also `family: "literature"` filter), `metrics.catalog` (MCP), registry JSON
`docs/metrics/metric-registry.json`, catalog markdown `docs/lab/reference/metrics/metric-catalog.md`, studio and CLI
metric listings (all from the registry).

Definition: 1. beat = ticksPerBeat(0), tol = beat/8. 2. Per track: for each note (duration > 0) b = floor((start + beat/2) / beat); d = start - b*beat; if |d| <= tol keep the smallest |d| per b (ties: earlier). 3. Tracks with >= 4 beat onsets take part; fewer than 2: both unknown. 4. CBS = mean over pairs |A and B| / |A or B|. 5. For beats in >= 2 tracks: population std of offsets / beat; CBD = mean; none: CBD unknown. normalized CBD = min(1, CBD/0.125). confidence = min(1, |union| / 64).

Unknown values carry `unknown: true`, value omitted, explanation `unknown: <reason>`.
Known values: raw in the units of the registry entry, normalized in 0..1, confidence in 0..1.
