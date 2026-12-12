# Contract: `harmony.melody_onset_chord_tone_ratio`

Surfaces: `evaluate.metrics` (MCP; also `family: "literature"` filter), `metrics.catalog` (MCP), registry JSON
`docs/metrics/metric-registry.json`, catalog markdown `docs/lab/reference/metrics/metric-catalog.md`, studio and CLI
metric listings (all from the registry).

Definition: 1. If the chord map is empty: unknown "no chord map". 2. line = melodyLineOf(c); empty: unknown "no melody line". 3. For each note with duration > 0: ch = chordSoundingAt(c, note.start) (half-open, last covering wins); skip when none; counted++; chord tone when pc(pitch) is in {pc(x) for x in ch.pitchClasses}. 4. counted == 0: unknown "no melody note starts inside a chord span". 5. raw = normalized = tones / counted; confidence = min(1, counted / 32).

Unknown values carry `unknown: true`, value omitted, explanation `unknown: <reason>`.
Known values: raw in the units of the registry entry, normalized in 0..1, confidence in 0..1.
