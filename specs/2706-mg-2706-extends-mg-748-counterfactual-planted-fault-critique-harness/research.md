# Research: MG-2706

- Decision: reuse MG-748 planting, mapping and arms unchanged. Rationale: the residual asks for checks on the same
  plantings; a second planting path would diverge. Alternatives: a fault list version 2 inside MG-748 (rejected: the
  frozen table and its hash would change, breaking MG-748's frozen record).
- Decision: normalized metric values from `computeAllMetrics`. Rationale: one 0..1 scale makes one tolerance (0.05) and
  one minimum (0.01) meaningful across metrics. Alternatives: raw values (rejected: units differ per metric).
- Decision: direction 0 allowed. Rationale: some mapped metrics (texture.density_arc, rhythm.accent_alignment,
  texture.register_occupancy, melody.leap_recovery, interval.gap_fill, expression.velocity_arc,
  expression.dynamic_arc_fit) have no fixed sign under the planting; stating a sign would be invented. Alternatives:
  drop them from the table (rejected: the table must cover every mapped metric).
- Decision: checker = MG-084 `promptAdherence`, the deterministic checker behind the brief route. Rationale: it is the
  one deterministic brief checker with tempo, key and metre items. Alternatives: MG-271 structure items (out of scope).
- Decision: melody masking only against same-program parts with a 3-semitone gap. Rationale: the residual names
  same-timbre parts; 3 semitones is a minor third, the smallest gap commonly used to separate a line. No new metric.
