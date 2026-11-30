# Data model: MG-207 Rhythm specialist

- **MetricGrid**: numerator, denominator, unit (ticks of a sixteenth), positions, groups (beat-group sizes in pulses of the denominator), weights (per position, 0..4).
- **BarProfile**: track, bar (1-based), meter text "N/D", onsets (count), positions (nearest grid index of every onset, clamped into the bar), density (onsets per denominator beat), syncopation, accent alignment, off-grid count.
- **TrackPair**: a, b, coincidence (|A ∩ B| / |A ∪ B| over (bar, position) onsets; 0 when both are empty).
- **RhythmFinding**: code (`rhythm.*`), severity, bar, track, section, explanation.
- **RhythmReview**: profiles, pairs, findings, summary, commentary, provenance, truncated.
- **RhythmRequest**: track, section, candidates 1..8, strategies (optional explicit list), partner track (optional).
- **RhythmCandidate**: id, strategy, seed, onsets ((bar, position) pairs), on-grid share, density, syncopation, accent alignment, distance to current, partner coincidence (-1 when no partner), score, rationale, transaction.
- **RhythmResult**: candidates, dropped reasons, error, provenance.

Errors: `orch.rhythm.bad_request`, `orch.rhythm.locked`, `orch.rhythm.infeasible`.
