# Research: MG-3027

- Decision: phrases from `detail::melodyPhrases`. Rationale: FR-003 needs the exact lengths the metric reads; calling the same function guarantees it. Alternative: a copy of the rule (could drift).
- Decision: cadences from `boundaryCadenceLabels` (MG-1420). Rationale: an existing per-section-end reading with labels and reasons, shown in the studio already. Alternatives: `checkCadences` with the seam settings (more unknowns, phrase ends at harmonic span onsets, not section ends).
- Decision: boundary tick = `barToTick(label.bar - 1)`; rest/no-rest from whether the first melody onset at or after it starts a phrase. Rationale: smallest rule that answers "closes a phrase without a rest".
- Decision: a cadence boundary = kind PAC, IAC, HC, PC or DC. Rationale: AC-2 asks about cadences; none/unknown are shown as reasons.
- Decision: cadence-split phrase lengths are not fed to any metric. Rationale: a changed meaning is a new @2 metric and a registry row (decision 325): needs research or owner ruling.
