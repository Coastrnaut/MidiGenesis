# Data Model: MG-3751

- **Refusal message**: `[code] POSITION: what is wrong; what to send`, POSITION one of `source`, `source_sha256`,
  `lanes[I].notes`, `lanes[I].notes[J]`, `scopes[I].notes[J]` (0-based I and J), or none.
- **CLI prefix**: `REQUEST line N: ` when POSITION exists in the request text (N 1-based).
- **Crossing hint**: the parent's unmatched crossing notes of the lane as `{start, duration, pitch, velocity}` in the
  entry's units.
