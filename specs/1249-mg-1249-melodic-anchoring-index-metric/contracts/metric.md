# Contract: `harmony.melodic_anchoring_index`

Surfaces: `evaluate.metrics` (MCP; also `family: "literature"` filter), `metrics.catalog` (MCP), registry JSON
`docs/metrics/metric-registry.json`, catalog markdown `docs/lab/reference/metrics/metric-catalog.md`, studio and CLI
metric listings (all from the registry).

Definition: 1. Empty chord map: unknown. 2. line = melodyLineOf(c); empty: unknown. 3. beat = timeMap.ticksPerBeat(0). For each note with duration > 0: structural when start % beat == 0 or duration >= beat, else inflections++ and skip. ch = chordSoundingAt(c, start); none: skip; counted++; anchored when pc in chord pcs. 4. counted == 0: unknown "no structural melody note inside a chord span". 5. raw = normalized = anchored / counted; confidence = min(1, counted / 32); explanation names anchored, counted and inflections.

Unknown values carry `unknown: true`, value omitted, explanation `unknown: <reason>`.
Known values: raw in the units of the registry entry, normalized in 0..1, confidence in 0..1.
