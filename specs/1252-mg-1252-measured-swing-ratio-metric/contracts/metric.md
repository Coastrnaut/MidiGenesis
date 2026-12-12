# Contract: `rhythm.measured_swing_ratio`

Surfaces: `evaluate.metrics` (MCP; also `family: "literature"` filter), `metrics.catalog` (MCP), registry JSON
`docs/metrics/metric-registry.json`, catalog markdown `docs/lab/reference/metrics/metric-catalog.md`, studio and CLI
metric listings (all from the registry).

Definition: 1. beat = ticksPerBeat(0), tol = beat/12. 2. Per track: sorted distinct onsets of notes with duration > 0. For each onset o0 with o0 within tol of a beat tick B: next onset o1 with 0.4*beat <= o1 - B <= 0.8*beat, then next onset o2 within tol of B + beat, and no onset strictly between o0 and o1 or o1 and o2; ratio = (o1-o0)/(o2-o1). 3. Fewer than 4 pairs: unknown. 4. raw = median; normalized = clamp((raw-1)/2); confidence = min(1, pairs/32).

Unknown values carry `unknown: true`, value omitted, explanation `unknown: <reason>`.
Known values: raw in the units of the registry entry, normalized in 0..1, confidence in 0..1.
