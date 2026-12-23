# Research: MG-2997

- R1 Where details live. Decision: in each family file next to the metric. Rationale: the helpers (`build`, `onsetAlignment`, grid code) are file-private; a detail function in the same file reuses them without copying the formula. Alternative: a separate file re-implementing the steps (rejected: drift risk).
- R2 Parity guard. Decision: the details' raw, value and unknown flag must equal the registry's computed MetricValue exactly; otherwise `analysis.details.parity`. Rationale: the details can never show a different number from the metric.
- R3 Choice of metrics. Decision: one per ask: harmony.chord_tone_duration (tracks, roles, chord source), form.repeated_block_coverage (blocks, 256-bar cap), texture.onset_alignment_excess (signed -1..1, pairs, span), groove.complementary_coverage (grid sampled to the last onset bar).
- R4 Chord origin. Decision: name the song's chord events; the song records no origin, so none is guessed.
- R5 CHART and registry: no value, row or CHART input changes; the command only reads.
