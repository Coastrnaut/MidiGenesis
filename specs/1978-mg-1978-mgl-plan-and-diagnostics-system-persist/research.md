# Research: MG-1978

- Decision: tolerance = max(10% of the brief length, one bar at the last section's tempo and metre).
  Rationale: MG-1968's realised-song check already uses 10%; the bar floor stops a 20-second brief failing on a 4-bar
  plan whose bars are long. Alternatives: fixed seconds (wrong for long songs); one bar only (too tight for 3-minute songs).
- Decision: a separate `lengthFit` field, not a third `PlanDivergence` field. Rationale: divergences can be adopted
  (`adoptPlanValue`, `--accept-plan-value`), and adopting a length has no meaning; a new divergence field would change
  the adoption record of stored projects. Alternative: kDivergenceLength (rejected for that reason).
- Decision: new `mgl::planLengthSeconds` including the pickup; `composer::estimatePlanSeconds` unchanged.
  Rationale: plan cards keep their output; the new check needs the pickup (edge case). Alternative: change the plan card
  (would change displayed text of stored projects).
- Decision: `mgl validate --brief` gives a warning, not an error. Rationale: AC-1 asks for the mismatch to be shown, and
  the person decides (FR-006); an error would refuse plans a person may want.
- Decision: no repair-prompt text. Rationale: FR-005; changing provider-bound text would change prompt hashes of
  recorded runs.

Planted faults (for tasks.md): F1 tolerance without the bar floor; F2 the notice skipped when the plan is longer than
the brief; F3 `length_fit` missing from the stored event (read back gives none).
